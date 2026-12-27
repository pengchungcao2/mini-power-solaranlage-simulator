"""Import the two baked web landscape states as packaged UI textures."""
from pathlib import Path
import unreal as ue

root = Path(ue.Paths.convert_relative_path_to_full(ue.Paths.project_dir()))
for state in ("Day", "Night"):
    file = root / "SourceArt" / "Dashboard" / ("Flow"+state+".png")
    task = ue.AssetImportTask()
    name = "T_Flow"+state
    for key, value in dict(filename=str(file), destination_path="/Game/Solarwerk/Surfaces",
                           destination_name=name, automated=True, save=False,
                           replace_existing=True, replace_existing_settings=True).items():
        task.set_editor_property(key, value)
    ue.AssetToolsHelpers.get_asset_tools().import_asset_tasks([task])
    tex = task.get_objects()[0]
    if not isinstance(tex, ue.Texture2D):
        raise RuntimeError("Missing "+name)
    tex.set_editor_property("compression_settings", ue.TextureCompressionSettings.TC_EDITOR_ICON)
    tex.set_editor_property("srgb", True)
    tex.set_editor_property("mip_gen_settings", ue.TextureMipGenSettings.TMGS_NO_MIPMAPS)
    tex.set_editor_property("never_stream", True)
    tex.set_editor_property("lod_group", ue.TextureGroup.TEXTUREGROUP_UI)
    if not ue.EditorAssetLibrary.save_loaded_asset(tex, False):
        raise RuntimeError("Could not save "+name)
    ue.log("SolarFlow ready "+tex.get_path_name())
