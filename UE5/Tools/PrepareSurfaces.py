"""Build the project's UE 5 surfaces from local maps, including the character and tree shaders."""
from pathlib import Path
import traceback
import unreal as ue

ROOT = Path(ue.Paths.convert_relative_path_to_full(ue.Paths.project_dir()))
SOURCES = ROOT / "SourceArt"
PACKAGE = "/Game/Solarwerk/Surfaces"
# Weathered outdoor surfaces get a large-scale stain layer. Rebuild them with
# -SolarRefreshPatina after changing that recipe.
PATINA = ("M_Clay", "M_Stucco", "M_Plaster", "M_Paving", "M_Brick")
TOOLS = ue.AssetToolsHelpers.get_asset_tools()
ASSETS = ue.EditorAssetLibrary
MAT = ue.MaterialEditingLibrary
PROPS = ue.MaterialProperty


def import_map(source, name, normal=False, packed=False):
    key = PACKAGE + "/" + name
    if ASSETS.does_asset_exist(key):
        return ASSETS.load_asset(key)
    task = ue.AssetImportTask()
    for field, value in {
        "filename": str(SOURCES / source), "destination_path": PACKAGE,
        "destination_name": name, "automated": True, "replace_existing": False,
        "save": False,
    }.items():
        task.set_editor_property(field, value)
    TOOLS.import_asset_tasks([task])
    textures = task.get_objects()
    if not textures:
        raise RuntimeError("Import failed for " + source)
    texture = textures[0]
    if normal:
        texture.set_editor_property("compression_settings", ue.TextureCompressionSettings.TC_NORMALMAP)
        texture.set_editor_property("srgb", False)
    if packed:
        texture.set_editor_property("compression_settings", ue.TextureCompressionSettings.TC_MASKS)
        texture.set_editor_property("srgb", False)
    if source in ("bau-brick.jpg", "bau-weathering.jpg"):
        # Both 768² photos repeat across the buildings. Make their GPU mip
        # chain without a padding seam or a second copy of the source photo.
        texture.set_editor_property("power_of_two_mode", ue.TexturePowerOfTwoSetting.STRETCH_TO_POWER_OF_TWO)
        texture.set_editor_property("mip_gen_settings", ue.TextureMipGenSettings.TMGS_FROM_TEXTURE_GROUP)
    if source == "bau-leaf-alpha.jpg":
        # Match the red-channel cutout used by M_Foliage as leaves recede.
        texture.set_editor_property("do_scale_mips_for_alpha_coverage", True)
        texture.set_editor_property("alpha_coverage_thresholds", ue.Vector4(.126, 0., 0., 0.))
    if not ASSETS.save_loaded_asset(texture, False):
        raise RuntimeError("Could not save " + source)
    return texture


def surface(name, source=None, size=220., with_normal=False):
    key = PACKAGE + "/" + name
    updating = ASSETS.does_asset_exist(key)
    # Opaque / masked overrides applied to the clustered scenery primitives
    # must have a cooked Nanite permutation. Set this before cooking, including
    # when upgrading an existing project without rebuilding the material graph.
    clustered = name != "M_Horizon" and not name.startswith("M_Work_")
    command = ue.SystemLibrary.get_command_line()
    refresh = (name.startswith('M_Work_') and '-SolarRefreshWork' in command) or (
        name == "M_Work_bark" and '-SolarRefreshBark' in command) or (
        name == "M_Horizon" and '-SolarRefreshSky' in command) or (
        name == "M_Work_field" and '-SolarRefreshField' in command) or (
        name in ("M_Pane", "M_Foliage") and '-SolarRefreshExterior' in command) or (
        name in PATINA and '-SolarRefreshPatina' in command)
    if updating and not refresh:
        if clustered:
            mat = ASSETS.load_asset(key)
            if not mat.get_editor_property("used_with_nanite"):
                mat.set_editor_property("used_with_nanite", True)
                if not ASSETS.save_loaded_asset(mat, False):
                    raise RuntimeError("Cannot persist Nanite usage for " + key)
                ue.log("Solarwerk Nanite surface " + key)
        ue.log("Solarwerk: preserving " + key)
        return
    shared = {"M_Meadow": "T_Grass", "M_Mineral": "T_Paving", "M_Stucco": "T_Plaster"}
    map_name = shared.get(name, name.replace("M_", "T_"))
    texture = import_map(source, map_name) if source else None
    if name == "M_Horizon" and not isinstance(texture, ue.TextureCube):
        raise RuntimeError("HDR was not imported as a cubemap")
    if updating:
        mat = ASSETS.load_asset(key)
        MAT.delete_all_material_expressions(mat)
    else:
        mat = TOOLS.create_asset(name, PACKAGE, ue.Material, ue.MaterialFactoryNew())
    if not mat:
        raise RuntimeError("Cannot create " + key)
    if clustered:
        mat.set_editor_property("used_with_nanite", True)

    def expr(kind, **fields):
        node = MAT.create_material_expression(mat, getattr(ue, "MaterialExpression" + kind), 0, 0)
        if not node:
            raise RuntimeError("Cannot create node " + kind)
        for field, value in fields.items():
            node.set_editor_property(field, value)
        return node

    def link(src, dest, pin=""):
        if not MAT.connect_material_expressions(src, "", dest, pin):
            raise RuntimeError("Cannot connect " + str(dest) + " " + pin)

    def output(src, prop):
        if not MAT.connect_material_property(src, "", prop):
            raise RuntimeError("Cannot bind " + str(prop))

    def pair(kind, a, b):
        result = expr(kind)
        link(a, result, "A")
        link(b, result, "B")
        return result

    def mul(a, b):
        return pair("Multiply", a, b)

    def mask(value, channels):
        result = expr("ComponentMask", r="r" in channels, g="g" in channels, b="b" in channels, a=False)
        link(value, result)
        return result

    def sample(tex, uv, sampler):
        node = expr("TextureSample", texture=tex, sampler_type=sampler)
        link(uv, node)
        return node

    def param(name_, value):
        return expr("ScalarParameter", parameter_name=name_, default_value=value)

    def custom_pin(label):
        pin = ue.CustomInput()
        pin.set_editor_property("input_name", label)
        return pin

    if name == "M_Horizon":
        mat.set_editor_property("shading_model", ue.MaterialShadingModel.MSM_UNLIT)
        mat.set_editor_property("two_sided", True)
        mat.set_editor_property("is_sky", True)
        direction = mul(expr("CameraVectorWS"), expr("Constant", r=-1.))
        # Reuse the local HDR for cloud structure only. Its horizon and
        # photographed sun would contradict the simulated date and heading.
        def cloud_field(xy_rotation, lift):
            ray = expr("Custom", code=xy_rotation, inputs=[custom_pin("Ray")],
                       output_type=ue.CustomMaterialOutputType.CMOT_FLOAT3)
            link(direction, ray, "Ray")
            above = pair("Add", ray, expr("Constant3Vector", constant=ue.LinearColor(0., 0., lift, 1.)))
            return sample(texture, above, ue.MaterialSamplerType.SAMPLERTYPE_LINEAR_COLOR)

        pins = {
            "Ray": direction, "Beam": expr("VectorParameter", parameter_name="ToSun", default_value=ue.LinearColor(-.5502, .63295, .54464, 1.)),
            "PhysicalSky": expr("SkyAtmosphereViewLuminance"),
            "Upper": cloud_field("return Ray;", .245),
            "Lower": cloud_field("return float3(-Ray.y, Ray.x, 0.62*Ray.z);", .31),
            "Cover": param("WeatherCover", 0.),
            "SkyGain": param("SkyGain", 4250.),
            "LowSunStyle": param("LowSunStyle", 0.),
            "SolarWest": param("SolarWest", 0.),
        }
        sky = expr("Custom", description="Solarwerk daylight and layered clouds",
                   code=(Path(__file__).with_name("WeatherSky.ush")).read_text(encoding="utf-8-sig"),
                   inputs=[custom_pin(pin) for pin in pins],
                   output_type=ue.CustomMaterialOutputType.CMOT_FLOAT3)
        for pin, value in pins.items():
            link(value, sky, pin)
        output(sky, PROPS.MP_EMISSIVE_COLOR)
    else:
        mat.set_editor_property("used_with_instanced_static_meshes", True)
        tint = expr("VectorParameter", parameter_name="Color", default_value=ue.LinearColor(1., 1., 1., 1.))
        if name.startswith("M_Work_"):
            # StaticMeshBuilder packs our linear vertex tints via ToFColor(true).
            # VertexColor returns normalized bytes in the vertex factory. Decode
            # once here, keeping the 8-bit precision where dark fibres need it.
            kind = name[7:]
            coded = mask(expr("VertexColor"), "rgb")
            paint = expr("Power", const_exponent=2.2)
            link(coded, paint, "Base")
            tint = mul(tint, paint)

            def constant(n):
                return expr("Constant", r=float(n))

            def add(a, b):
                return pair("Add", a, b)

            def amplify(normal, strength):
                scale = expr("Constant3Vector", constant=ue.LinearColor(strength, strength, 1., 0.))
                normalise = expr("Normalize")
                link(mul(normal, scale), normalise)
                output(normalise, PROPS.MP_NORMAL)

            rough = {"plain": .62, "skin": .58, "glass": .115, "lens": .15, "metal": .34,
                     "rubber": .73, "cloth": .81, "foliage": .79, "sprig": .79, "field": .88, "bark": .87}[kind]
            gloss = param("Roughness", rough)
            metal = .68 if kind == "metal" else 0.
            if kind in ("cloth", "rubber"):
                textile = kind == "cloth"
                rate = .49 if textile else 1.16
                uv = expr("TextureCoordinate", u_tiling=rate, v_tiling=rate)
                linear = ue.MaterialSamplerType.SAMPLERTYPE_COLOR
                grain = import_map("cotton_jersey_rough_1k.jpg", "T_Work_Grain")
                wear = mask(sample(grain, uv, linear), "g")
                if textile:
                    cloth = import_map("cotton_jersey_diff_1k.jpg", "T_Work_Jersey")
                    cloth_n = import_map("cotton_jersey_nor_dx_1k.jpg", "T_Work_Jersey_N", True)
                    thread = mask(sample(cloth, uv, linear), "g")
                    tint = mul(tint, mul(thread, constant(1.58)))
                    amplify(sample(cloth_n, uv, ue.MaterialSamplerType.SAMPLERTYPE_NORMAL), 1.48)
                    gloss = add(mul(gloss, constant(.78)), mul(wear, constant(.31)))
                else:
                    # Nitrile has a finer, less reflective grip than the knit backing.
                    gloss = add(mul(gloss, constant(.76)), mul(wear, constant(.29)))
                    tint = mul(tint, add(constant(.76), mul(wear, constant(.36))))
            elif kind == "lens":
                mat.set_editor_property("blend_mode", ue.BlendMode.BLEND_TRANSLUCENT)
                mat.set_editor_property("translucency_lighting_mode",
                                        ue.TranslucencyLightingMode.TLM_SURFACE_PER_PIXEL_LIGHTING)
                output(add(param("Opacity", .35), mul(expr("Fresnel"), constant(.42))), PROPS.MP_OPACITY)
            elif kind == "skin":
                mat.set_editor_property("shading_model", ue.MaterialShadingModel.MSM_SUBSURFACE)
                scatter = expr("Constant3Vector", constant=ue.LinearColor(.42, .18, .12, 0.))
                output(mul(tint, scatter), PROPS.MP_SUBSURFACE_COLOR)
                output(constant(.86), PROPS.MP_OPACITY)
            elif kind == "foliage":
                mat.set_editor_property("blend_mode", ue.BlendMode.BLEND_MASKED)
                mat.set_editor_property("opacity_mask_clip_value", .126)
                mat.set_editor_property("two_sided", True)
                mat.set_editor_property("shading_model", ue.MaterialShadingModel.MSM_TWO_SIDED_FOLIAGE)
                uv = expr("TextureCoordinate", u_tiling=.495, v_tiling=.495)
                tint = mul(tint, sample(import_map("bau-leaf-color.jpg", "T_Foliage"), uv,
                                        ue.MaterialSamplerType.SAMPLERTYPE_COLOR))
                alpha = sample(import_map("bau-leaf-alpha.jpg", "T_LeafMask"), uv,
                               ue.MaterialSamplerType.SAMPLERTYPE_COLOR)
                output(mul(mask(alpha, "r"), param("Density", 1.)), PROPS.MP_OPACITY_MASK)
                output(mul(tint, param("ThroughLeaf", .47)), PROPS.MP_SUBSURFACE_COLOR)
                # A shallow travelling ripple in centimetres, with long gusts and finer flutter.
                # Neighboring cards meet at the same offset regardless of how they are rotated.
                pos = expr("WorldPosition")
                clock = expr("Time")
                def gust(hz, direction):
                    axis = expr("Constant3Vector", constant=ue.LinearColor(*direction, 0.))
                    phase = add(mul(clock, constant(hz)), pair("DotProduct", pos, axis))
                    wave = expr("Sine")
                    link(phase, wave)
                    return wave
                slow = gust(.197, (.0016, -.0009, .00055))
                fast = gust(.71, (.009, .006, -.004))
                amount = add(mul(slow,constant(.52)), mul(fast, constant(.16)))
                move = expr("Constant3Vector", constant=ue.LinearColor(.48, 1., .17, 0.))
                output(mul(move, mul(amount, param("Breeze", 1.))), PROPS.MP_WORLD_POSITION_OFFSET)
            elif kind == "sprig":
                # These leaves and seed heads have their own physical contours.
                # Wind is continuous with the upper canopy. Red on UV.x marks
                # exposure at the stem tips, falling to zero at their roots.
                mat.set_editor_property("two_sided", True)
                mat.set_editor_property("shading_model", ue.MaterialShadingModel.MSM_TWO_SIDED_FOLIAGE)
                output(mul(tint, constant(.34)), PROPS.MP_SUBSURFACE_COLOR)
                uv = expr("TextureCoordinate")
                sun = expr("Constant3Vector", constant=ue.LinearColor(.0016, -.0009, .00055, 0.))
                soil = pair("DotProduct", expr("WorldPosition"), sun)
                phase = add(mul(expr("Time"), constant(.197)), soil)
                wind = expr("Sine")
                link(phase, wind)
                axis = expr("Constant3Vector", constant=ue.LinearColor(.35, .9, .10, 0.))
                output(mul(axis, mul(wind, mask(uv, "r"))), PROPS.MP_WORLD_POSITION_OFFSET)
            elif kind == "field":
                # Plot colouring and tractor tracks belong to the geometry.
                # Across the entire valley retain world-scale variation,
                # independent of the irregular width of each agricultural strip.
                ground = mask(expr("WorldPosition"), "rg")
                other = pair("AppendVector", mask(ground, "g"), mask(ground, "r"))
                field_tex = import_map("art-leafy_grass.jpg", "T_Grass")
                noise = []
                for axes, metres, weight in ((ground, 3.15, .55), (other, 17.4, .30), (ground, 45.7, .15)):
                    uv = mul(axes, constant(.01/metres))
                    c = sample(field_tex, uv, ue.MaterialSamplerType.SAMPLERTYPE_COLOR)
                    noise.append(mul(mask(c, "g"), constant(weight)))
                signal = add(add(noise[0], noise[1]), noise[2])
                # Roads, verges and meadow are one continuous mesh. Use the
                # painted asphalt's low chroma and cool cast to keep it dark
                # in snow. Wet wheel tracks reflect more than wet vegetation.
                params = {"BaseTint": tint, "Paint": coded, "Grain": signal, "Dry": gloss,
                          "Rain": param("Wetness", 0.), "Frost": param("SnowCover", 0.)}
                ground_weather = expr("Custom", description="Pavement and pasture",
                                      inputs=[custom_pin(pin) for pin in params],
                                      output_type=ue.CustomMaterialOutputType.CMOT_FLOAT4, code="""
float pavement = 1.0 - smoothstep(0.008,0.062,max(Paint.r,Paint.g)-Paint.b);
float patch = smoothstep(0.07,0.33,Grain);
float wet = Rain * pavement;
float3 base = BaseTint.rgb*(0.62+Grain*1.577);
float3 powder = float3(0.7,0.765,0.845)*(0.65+0.36*patch);
float3 slush = base*float3(1.4,1.43,1.48)+patch*0.055;
base = lerp(base,lerp(powder,slush,pavement),Frost);
base *= 1.0 - 0.17*Rain - wet*(0.17 + 0.21*patch);
// Reduce green spill in standing water and preserve broken highlights on
// wet asphalt. The same grain drives dry aggregate and the shallow films.
float film = 1.0 - smoothstep(0.20,0.68,patch);
base *= lerp(float3(1.,1.,1.),float3(.88,.81,1.10),wet);
float roughness = lerp(Dry-0.09*Rain, 0.34+0.16*patch-0.23*film, wet);
return float4(base, roughness);
""")
                for pin, value in params.items():
                    link(value, ground_weather, pin)
                tint = mask(ground_weather, "rgb")
                gloss = expr("ComponentMask", r=False, g=False, b=False, a=True)
                link(ground_weather, gloss)
            elif kind == "bark":
                # The ring seam and the V direction are authored along the limb,
                # so the grain, ridges and occlusion turn together at each fork.
                uv = expr("TextureCoordinate")
                stem = import_map("trident_maple_bark_diff_1k.jpg", "T_Trident")
                relief = import_map("trident_maple_bark_nor_dx_1k.jpg", "T_Trident_N", normal=True)
                arm = import_map("trident_maple_bark_arm_1k.jpg", "T_Trident_ARM", packed=True)
                bark = sample(stem, uv, ue.MaterialSamplerType.SAMPLERTYPE_COLOR)
                tint = mul(tint, mul(bark, constant(1.13)))
                amplify(sample(relief, uv, ue.MaterialSamplerType.SAMPLERTYPE_NORMAL), .81)
                mask_map = sample(arm, uv, ue.MaterialSamplerType.SAMPLERTYPE_MASKS)
                gloss = add(mul(gloss, constant(.22)), mul(mask(mask_map, "g"), constant(.78)))
                output(mask(mask_map, "r"), PROPS.MP_AMBIENT_OCCLUSION)
            output(gloss, PROPS.MP_ROUGHNESS)
            output(param("Metallic", metal), PROPS.MP_METALLIC)
        else:
            output(param("Roughness", .6), PROPS.MP_ROUGHNESS)
            output(param("Metallic", 0.), PROPS.MP_METALLIC)
        if name == "M_Pane":
            # Only selected rooms receive a low, warm interior glow at dusk.
            amber = expr("VectorParameter", parameter_name="Interior",
                         default_value=ue.LinearColor(1., .57, .29, 1.))
            # A sky-facing laminate reflects more of the cloudy horizon at
            # grazing angles. A down-facing surface cannot see the sky.
            sky = expr("Custom", description="Sky in panel glass",
                       inputs=[custom_pin("NormalWS"), custom_pin("ViewWS")],
                       output_type=ue.CustomMaterialOutputType.CMOT_FLOAT3, code="""
float3 r = reflect(-ViewWS,NormalWS);
float edge = 1.-saturate(dot(NormalWS,ViewWS));
float3 colour = lerp(float3(.41,.59,.79),float3(.12,.27,.54),saturate(r.z));
return colour * (.75+2.35*edge*edge) * smoothstep(-.08,.12,r.z) * saturate(1.+NormalWS.z);
""")
            link(expr("PixelNormalWS"), sky, "NormalWS")
            link(expr("CameraVectorWS"), sky, "ViewWS")
            # A broad pool of light behind the actual pane, with a dimmer
            # jamb and ceiling. Other uses of this material (including the
            # porch diffuser and cells) retain their uniform emission.
            pool = expr("Custom", description="Falloff inside the window reveal",
                        inputs=[custom_pin("PaneUV"), custom_pin("RoomFalloff")],
                        output_type=ue.CustomMaterialOutputType.CMOT_FLOAT1, code="""
float2 t = saturate(PaneUV);
float2 fromLamp = (t-float2(.36,.42))*float2(1.38,1.21);
float2 rim = min(t,1.-t);
float border = smoothstep(0.,.16,min(rim.x,rim.y));
return lerp(1.,(.52+.86*saturate(1.-1.48*dot(fromLamp,fromLamp)))*(.61+.39*border), RoomFalloff);
""")
            link(expr("TextureCoordinate"), pool, "PaneUV")
            link(param("RoomFalloff", 0.), pool, "RoomFalloff")
            output(pair("Add", mul(mul(amber, pool), param("Night", 0.)), mul(sky, param("SkyReturn", 0.))),
                   PROPS.MP_EMISSIVE_COLOR)
        elif name == "M_Foliage":
            # Keep the midrib opaque while allowing soft light through the blade.
            mat.set_editor_property("shading_model", ue.MaterialShadingModel.MSM_TWO_SIDED_FOLIAGE)
            # Two deciduous branch variants on the top row, two fir variants below.
            # The mask is imported as an sRGB texture, 0.39 maps to ~0.126 in linear.
            opacity = import_map("bau-leaf-alpha.jpg", "T_LeafMask")
            mat.set_editor_property("blend_mode", ue.BlendMode.BLEND_MASKED)
            mat.set_editor_property("opacity_mask_clip_value", .126)
            mat.set_editor_property("two_sided", True)
            coord = expr("TextureCoordinate", u_tiling=.495, v_tiling=.495)
            shift = pair("AppendVector", param("TileU", .0025), param("TileV", .0025))
            uv = pair("Add", coord, shift)
            tint = mul(tint, sample(texture, uv, ue.MaterialSamplerType.SAMPLERTYPE_COLOR))
            alpha = sample(opacity, uv, ue.MaterialSamplerType.SAMPLERTYPE_COLOR)
            output(mul(mask(alpha, "r"), param("Density", 1.)), PROPS.MP_OPACITY_MASK)
            output(mul(tint, param("LeafTransmission", .43)), PROPS.MP_SUBSURFACE_COLOR)
        elif name == "M_Meadow":
            # Mix scales to keep the near grass detailed without repeating
            # the same two-metre patch across the full width of the field.
            field = mask(expr("WorldPosition"), "rg")
            reverse = pair("AppendVector", mask(field, "g"), mask(field, "r"))
            layers = []
            for position, metres, weight in ((field, 1.95, .63), (reverse, 8.53, .24), (field, 31.7, .13)):
                uv = mul(position, expr("Constant", r=.01/metres))
                colour = sample(texture, uv, ue.MaterialSamplerType.SAMPLERTYPE_COLOR)
                layers.append(mul(colour, expr("Constant", r=weight)))
            tint = mul(tint, pair("Add", pair("Add", layers[0], layers[1]), layers[2]))
        elif texture:
            # World-space triplanar sampling avoids stretching planks, terrain and plaster
            # over cubes of very different sizes. Squared normal components sum to one.
            pos = mul(expr("WorldPosition"), expr("Constant", r=1./size))
            if with_normal:
                # PixelNormalWS would be recursive on the Normal input.
                mat.set_editor_property("tangent_space_normal", False)
                n = expr("VertexInterpolator")
                link(expr("VertexNormalWS"), n)
                detail = import_map("stucco.jpg", "T_StuccoNormal", True)
                perturbations = []
                zero, invert = expr("Constant", r=0.), expr("Constant", r=-1.)
            else:
                n = expr("PixelNormalWS")
            weights = mul(n, n)
            planes = []
            for swizzle, component in (("gb", "r"), ("rb", "g"), ("rg", "b")):
                uv, weight = mask(pos, swizzle), mask(weights, component)
                texel = sample(texture, uv, ue.MaterialSamplerType.SAMPLERTYPE_COLOR)
                planes.append(mul(texel, weight))
                if with_normal:
                    # The OpenGL source has +Y up, the projected V increases
                    # down the image. Align the two slopes with world axes.
                    tangent = sample(detail, uv, ue.MaterialSamplerType.SAMPLERTYPE_NORMAL)
                    du, dv = mask(tangent, "r"), mul(mask(tangent, "g"), invert)
                    x, y, z = {"r": (zero, du, dv), "g": (du, zero, dv), "b": (du, dv, zero)}[component]
                    delta = pair("AppendVector", pair("AppendVector", x, y), z)
                    perturbations.append(mul(delta, weight))
            base = pair("Add", pair("Add", planes[0], planes[1]), planes[2])
            if name == "M_Mineral":
                # The concrete scan contains large pale stones. A restrained
                # monochrome mix keeps the flat roof and plinth neutral.
                base = pair("Add", expr("Constant", r=.71),
                            mul(mask(base, "g"), expr("Constant", r=1.77)))
            if name in PATINA:
                # No roof, wall or terrace is one even colour. Read the same
                # scan again at the scale of a facade, from above and from the
                # side, and use it as a soft monochrome stain around one.
                world = expr("WorldPosition")
                wide = sample(texture, mul(mask(world, "rg"), expr("Constant", r=1./(size*7.3))),
                              ue.MaterialSamplerType.SAMPLERTYPE_COLOR)
                tall = sample(texture, mul(mask(world, "gb"), expr("Constant", r=1./(size*4.1))),
                              ue.MaterialSamplerType.SAMPLERTYPE_COLOR)
                mix = pair("Add", mul(mask(wide, "g"), expr("Constant", r=.6)),
                           mul(mask(tall, "g"), expr("Constant", r=.4)))
                # Pale render hides an even stain, so the two wall surfaces get more.
                # The clay roof gets half: its tiles already differ one by one.
                strength = 1.3 if name in ("M_Stucco", "M_Plaster") else .28 if name == "M_Clay" else .55
                drift = mul(pair("Subtract", mix, expr("Constant", r=.5)), param("Patina", strength))
                base = mul(base, pair("Add", expr("Constant", r=1.), drift))
            tint = mul(tint, base)
            if with_normal:
                first, second, third = perturbations
                relief = mul(pair("Add", pair("Add", first, second), third), param("Relief", .42))
                normal = expr("Normalize")
                link(pair("Add", n, relief), normal)
                output(normal, PROPS.MP_NORMAL)
        output(tint, PROPS.MP_BASE_COLOR)
    MAT.layout_material_expressions(mat)
    if "-SolarDeferShaders" not in ue.SystemLibrary.get_command_line():
        MAT.recompile_material(mat)
    if not ASSETS.save_loaded_asset(mat, False):
        raise RuntimeError("Cannot save material " + key)
    ue.log("Solarwerk created " + key)


failures = []
for recipe in [
    ("M_Surface",), ("M_Grass", "art-leafy_grass.jpg", 195.),
    ("M_Paving", "art-concrete_floor_01.jpg", 243.),
    ("M_Plaster", "art-beige_wall_002.jpg", 196.),
    ("M_Timber", "wood.jpg", 120.), ("M_Gravel", "grit.jpg", 186.),
    ("M_Horizon", "sky.hdr"),
    ("M_Brick", "bau-brick.jpg", 125.), ("M_Bark", "bau-bark.jpg", 112.),
    ("M_Clay", "bau-weathering.jpg", 110.), ("M_Foliage", "bau-leaf-color.jpg"),
    ("M_Meadow", "art-leafy_grass.jpg"), ("M_Pane",),
    ("M_Mineral", "art-concrete_floor_01.jpg", 132.),
    ("M_Stucco", "art-beige_wall_002.jpg", 196., True),
    *(("M_Work_" + s,) for s in ("plain", "cloth", "rubber", "metal", "glass", "skin", "lens", "bark", "foliage", "field", "sprig")),
]:
    if "-SolarOnlyWeather" in ue.SystemLibrary.get_command_line() and recipe[0] not in ("M_Horizon", "M_Work_field", "M_Pane", "M_Foliage"):
        continue
    try:
        surface(*recipe)
    except Exception:
        failures.append(recipe[0])
        ue.log_warning(traceback.format_exc())
if failures:
    raise RuntimeError("Solarwerk fallback surfaces required for " + ", ".join(failures))
