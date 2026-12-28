"""Creates the few binary assets the game needs: three materials, the sounds and two maps. Run by the Unreal editor."""
import glob, os
import unreal

tools = unreal.AssetToolsHelpers.get_asset_tools()
lib = unreal.EditorAssetLibrary
mel = unreal.MaterialEditingLibrary
P = unreal.MaterialProperty


def material(name):
    path = "/Game/Art/" + name
    if lib.does_asset_exist(path):
        lib.delete_asset(path)
    return tools.create_asset(name, "/Game/Art", unreal.Material, unreal.MaterialFactoryNew())


def constant(m, value, prop):
    e = mel.create_material_expression(m, unreal.MaterialExpressionConstant, -300, 300)
    e.set_editor_property("r", value)
    mel.connect_material_property(e, "", prop)


def vertex_colour(m):
    vc = mel.create_material_expression(m, unreal.MaterialExpressionVertexColor, -700, 0)
    power = mel.create_material_expression(m, unreal.MaterialExpressionPower, -450, 0)
    power.set_editor_property("const_exponent", 2.2)
    mel.connect_material_expressions(vc, "", power, "Base")
    return power


def finish(m):
    mel.set_material_usage(m, unreal.MaterialUsage.MATUSAGE_INSTANCED_STATIC_MESHES)
    mel.recompile_material(m)
    lib.save_loaded_asset(m)


m = material("M_LowPoly")
mel.connect_material_property(vertex_colour(m), "", P.MP_BASE_COLOR)
constant(m, .95, P.MP_ROUGHNESS)
constant(m, .15, P.MP_SPECULAR)
finish(m)

m = material("M_Glow")
colour = vertex_colour(m)
mel.connect_material_property(colour, "", P.MP_BASE_COLOR)
bright = mel.create_material_expression(m, unreal.MaterialExpressionMultiply, -200, 150)
bright.set_editor_property("const_b", 3.0)
mel.connect_material_expressions(colour, "", bright, "A")
mel.connect_material_property(bright, "", P.MP_EMISSIVE_COLOR)
finish(m)

m = material("M_Water")
c = mel.create_material_expression(m, unreal.MaterialExpressionConstant3Vector, -300, 0)
c.set_editor_property("constant", unreal.LinearColor(.05, .16, .19, 1))
mel.connect_material_property(c, "", P.MP_BASE_COLOR)
constant(m, .18, P.MP_ROUGHNESS)
finish(m)

for wav in glob.glob(os.path.join(os.environ["HUNT_SOUNDS"], "*.wav")):
    t = unreal.AssetImportTask()
    t.filename = wav
    t.destination_path = "/Game/Sounds"
    t.automated = t.save = t.replace_existing = True
    tools.import_asset_tasks([t])

levels = unreal.EditorLevelLibrary
for name, mode in (("Forest", "HuntGameMode"), ("MainMenu", "MenuGameMode")):
    path = "/Game/Maps/" + name
    if lib.does_asset_exist(path):
        levels.load_level(path)
        for a in levels.get_all_level_actors():
            if a.get_class().get_name() == "ForestWorld":
                levels.destroy_actor(a)
    else:
        levels.new_level(path)
    levels.spawn_actor_from_class(unreal.load_class(None, "/Script/HuntGame.ForestWorld"), unreal.Vector(0, 0, 0))
    world = levels.get_editor_world()
    world.get_world_settings().set_editor_property("default_game_mode", unreal.load_class(None, "/Script/HuntGame." + mode))
    levels.save_current_level()
unreal.log("HUNT ASSETS DONE")
