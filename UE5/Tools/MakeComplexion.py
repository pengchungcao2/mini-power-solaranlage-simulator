"""Import only operator textures and materials, before SolarModels -OnlyModel=portrait.

UnrealEditor-Cmd.exe Solarwerk.uproject -run=pythonscript -script=.../Tools/MakeComplexion.py
Enable PythonScriptPlugin and EditorScriptingUtilities as for PrepareSurfaces.
The four named texture assets are refreshed explicitly on a rerun.
"""
import json
from pathlib import Path
import unreal as ue


PROJECT = Path(ue.Paths.convert_relative_path_to_full(ue.Paths.project_dir()))
SOURCES = PROJECT / "SourceArt/Portrait"
SURFACES = "/Game/Solarwerk/Surfaces"
TOOLS = ue.AssetToolsHelpers.get_asset_tools()
ASSETS = ue.EditorAssetLibrary
MAT = ue.MaterialEditingLibrary
PROPS = ue.MaterialProperty
TYPE = ue.MaterialSamplerType
META = json.loads((SOURCES / "OperatorMotion.json").read_text(encoding="ascii"))
if META["poses"] != ["BlinkHalf", "BlinkShut", "Effort", "Breathe",
                     "Acknowledge", "Attention", "LookDown", "LookLeft"]:
    raise RuntimeError("The animation texture and gameplay controls are out of sync")


def texture(tag):
    name = "T_Operator"+tag
    file = SOURCES/("Operator"+tag+".png")
    if not file.is_file():
        raise FileNotFoundError(file)
    job = ue.AssetImportTask()
    for key, value in dict(filename=str(file), destination_path=SURFACES,
                           destination_name=name, automated=True, save=False,
                           replace_existing=True, replace_existing_settings=True).items():
        job.set_editor_property(key, value)
    TOOLS.import_asset_tasks([job])
    imported = job.get_objects()
    if not imported or not isinstance(imported[0], ue.Texture2D):
        raise RuntimeError("Could not import "+str(file))
    obj = imported[0]
    if obj.get_name() != name:
        raise RuntimeError("Unexpected texture destination: "+obj.get_path_name())
    jpg = ue.TextureCompressionSettings
    if tag == "Motion":
        # RGBA8 without gamma, compression, filtering or generated mips.
        for key, value in dict(compression_settings=jpg.TC_VECTOR_DISPLACEMENTMAP,
                               srgb=False, filter=ue.TextureFilter.TF_NEAREST,
                               mip_gen_settings=ue.TextureMipGenSettings.TMGS_NO_MIPMAPS,
                               never_stream=True).items():
            obj.set_editor_property(key, value)
    elif tag == "Pores":
        obj.set_editor_property("compression_settings", jpg.TC_NORMALMAP)
        obj.set_editor_property("srgb", False)
    else:
        obj.set_editor_property("compression_settings", jpg.TC_DEFAULT)
        obj.set_editor_property("srgb", True)
    if not ASSETS.save_loaded_asset(obj, False):
        raise RuntimeError("Could not save "+name)
    ue.log("SolarPortrait texture "+obj.get_path_name())
    return obj


def material(kind, maps):
    name = "M_Work_"+kind
    asset = SURFACES+"/"+name
    if ASSETS.does_asset_exist(asset):
        mat = ASSETS.load_asset(asset)
        MAT.delete_all_material_expressions(mat)
    else:
        mat = TOOLS.create_asset(name, SURFACES, ue.Material, ue.MaterialFactoryNew())
    if not mat:
        raise RuntimeError("Cannot create "+asset)
    mat.set_editor_property("used_with_instanced_static_meshes", True)

    def expr(node, **properties):
        result = MAT.create_material_expression(mat, getattr(ue, "MaterialExpression"+node), 0, 0)
        if not result:
            raise RuntimeError("Cannot create "+node)
        for key, value in properties.items():
            result.set_editor_property(key, value)
        return result

    def link(src, dest, target="", output=""):
        if not MAT.connect_material_expressions(src, output, dest, target):
            raise RuntimeError(f"Cannot connect {src} {output} to {dest} {target}")
        return dest

    def out(src, prop, pin=""):
        if not MAT.connect_material_property(src, pin, prop):
            raise RuntimeError(f"Cannot connect to {prop}")

    def op(name_, a, b):
        result = expr(name_)
        link(a, result, "A")
        link(b, result, "B")
        return result

    def add(a, b):
        return op("Add", a, b)

    def mul(a, b):
        return op("Multiply", a, b)

    def scale(n):
        return expr("Constant", r=float(n))

    def vec(x, y, z):
        return expr("Constant3Vector", constant=ue.LinearColor(x, y, z, 0.))

    def pow_(value, power):
        return link(value, expr("Power", const_exponent=power), "Base")

    def tint():
        raw = link(expr("VertexColor"), expr("ComponentMask", r=True, g=True, b=True, a=False))
        return pow_(raw, 2.2)

    def wpo():
        uv = expr("TextureCoordinate", coordinate_index=1)
        params = [expr("VectorParameter", parameter_name="OperatorPose"+str(j),
                       default_value=ue.LinearColor(0., 0., 0., 0.)) for j in range(2)]
        neutral = scale(-128./255.)
        terms = []
        for j, distance in enumerate(META["decode"]):
            address = add(uv, expr("Constant2Vector", r=.25*(j % 4), g=.5*(j//4)))
            sample = expr("TextureSample", texture=maps["Motion"],
                          sampler_type=TYPE.SAMPLERTYPE_LINEAR_COLOR,
                          mip_value_mode=ue.TextureMipValueMode.TMVM_MIP_LEVEL,
                          automatic_view_mip_bias=False, const_mip_value=0)
            link(address, sample, "Coordinates")
            # Evaluate the masks in the vertex shader before interpolation.
            weight = expr("Multiply")
            link(params[j//4], weight, "A", "RGBA"[j % 4])
            link(scale(distance), weight, "B")
            terms.append(mul(add(sample, neutral), weight))
        while len(terms) > 1:
            terms = [add(l, r) for l, r in zip(terms[::2], terms[1::2])]
        if kind in ("dermis", "strands"):
            # The face is rigidly attached to the helmet. Blend the base of
            # the neck into chest space around the same joint as the head.
            v = expr("PreSkinnedPosition")
            def channel(value, component):
                return link(value, expr("ComponentMask", r=False, g=component=="y",
                                        b=component=="z", a=component=="w"))
            def falloff(axis, hi, length):
                return link(add(scale(hi/length), mul(channel(v, axis), scale(-1./length))),
                            expr("Saturate"))
            k = mul(falloff("z", -7.5, 8.5), falloff("y", 8., 3.))
            k = mul(mul(k, k), add(scale(3.), mul(scale(-2.), k)))
            neck = expr("VectorParameter", parameter_name="OperatorNeck",
                        default_value=ue.LinearColor(0., 0., 0., 1.))
            qw = expr("Add")
            link(neck, qw, "A", "A")
            link(scale(-1.), qw, "B")
            q = link(op("AppendVector", mul(neck, k), add(scale(1.), mul(qw, k))),
                     expr("Normalize"))
            r = link(q, expr("ComponentMask", r=True, g=True, b=True, a=False))
            p = add(v, vec(0., 2.42, 9.33))
            t = add(op("CrossProduct", r, p), mul(channel(q, "w"), p))
            terms[0] = add(terms[0], mul(scale(2.), op("CrossProduct", r, t)))
        transform = expr("Transform",
                         transform_source_type=ue.MaterialVectorCoordTransformSource.TRANSFORMSOURCE_INSTANCE,
                         transform_type=ue.MaterialVectorCoordTransform.TRANSFORM_WORLD)
        link(terms[0], transform)
        out(transform, PROPS.MP_WORLD_POSITION_OFFSET)

    if kind != "cornea":
        wpo()
    if kind == "dermis":
        mat.set_editor_property("shading_model", ue.MaterialShadingModel.MSM_SUBSURFACE)
        detail = expr("TextureSample", texture=maps["Surface"], sampler_type=TYPE.SAMPLERTYPE_COLOR)
        base = mul(tint(), mul(detail, scale(2.01)))
        out(detail, PROPS.MP_ROUGHNESS, "A")
        out(mul(base, vec(.56, .26, .17)), PROPS.MP_SUBSURFACE_COLOR)
        out(scale(.907), PROPS.MP_OPACITY)
        out(scale(.35), PROPS.MP_SPECULAR)
        out(expr("TextureSample", texture=maps["Pores"], sampler_type=TYPE.SAMPLERTYPE_NORMAL), PROPS.MP_NORMAL)
    elif kind == "cornea":
        # Broad skylight and a travelling glint, both driven by the current
        # view direction, on a separate rotating globe for each eye.
        iris = expr("TextureSample", texture=maps["Iris"], sampler_type=TYPE.SAMPLERTYPE_COLOR)
        reflect = expr("ReflectionVectorWS")
        # A small off-axis fill reflection stays below the helmet peak.
        # Derive it from view and corneal curvature so it can travel
        # independently of the pupil as each eye turns.
        fill = link(add(expr("CameraVectorWS"), vec(-.147, .093, .262)), expr("Normalize"))
        window = op("DotProduct", reflect, fill)
        shine = link(window, expr("Saturate"))
        glint = add(mul(pow_(shine, 37.), scale(.105)), mul(pow_(shine, 193.), scale(1.13)))
        base = add(iris, mul(vec(.88, .945, 1.), glint))
        out(scale(.112), PROPS.MP_ROUGHNESS)
        out(scale(.54), PROPS.MP_SPECULAR)
    else:
        mat.set_editor_property("two_sided", kind in ("strands", "lacrimal"))
        base = tint()
        out(scale(dict(strands=.721, enamel=.34, lacrimal=.166)[kind]), PROPS.MP_ROUGHNESS)
        out(scale(dict(strands=.245, enamel=.41, lacrimal=.45)[kind]), PROPS.MP_SPECULAR)
    out(base, PROPS.MP_BASE_COLOR)
    MAT.layout_material_expressions(mat)
    if "-SolarDeferShaders" not in ue.SystemLibrary.get_command_line():
        MAT.recompile_material(mat)
    if not ASSETS.save_loaded_asset(mat, False):
        raise RuntimeError("Cannot save "+asset)
    ue.log("SolarPortrait material "+asset)


maps = {tag: texture(tag) for tag in ("Motion", "Surface", "Pores", "Iris")}
for kind in ("dermis", "strands", "enamel", "lacrimal", "cornea"):
    material(kind, maps)
ue.log("SolarPortrait finished 4 textures and 5 materials")
