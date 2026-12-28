"""Creates the binary assets the game needs: materials, pictures, sounds and two maps. Run by the Unreal editor.

HUNT_SOUNDS and HUNT_PICTURES are the folders that make_sounds.py, make_leaves.py and make_ui.py wrote to.
"""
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
# The alpha of the colour is how matte it is, so metal and glass can shine.
alpha = mel.create_material_expression(m, unreal.MaterialExpressionVertexColor, -700, 300)
for shiny, matte, prop, y in ((.22, .95, P.MP_ROUGHNESS, 250), (.6, .15, P.MP_SPECULAR, 400)):
    mix = mel.create_material_expression(m, unreal.MaterialExpressionLinearInterpolate, -300, y)
    mix.set_editor_property("const_a", shiny)
    mix.set_editor_property("const_b", matte)
    mel.connect_material_expressions(alpha, "A", mix, "Alpha")
    mel.connect_material_property(mix, "", prop)
finish(m)

# The same, with soft brush strokes and small blades of colour painted over the ground.
m = material("M_Ground")
paint = mel.create_material_expression(m, unreal.MaterialExpressionCustom, -200, 0)
inputs = []
for name in ("C", "W", "D"):
    i = unreal.CustomInput()
    i.set_editor_property("input_name", name)
    inputs.append(i)
paint.set_editor_property("inputs", inputs)
paint.set_editor_property("output_type", unreal.CustomMaterialOutputType.CMOT_FLOAT3)
paint.set_editor_property("code", """struct F {
  float h(float2 p) { p = frac(p * float2(.1031, .1030)); p += dot(p, p.yx + 33.33); return frac((p.x + p.y) * p.x); }
  float n(float2 p) { float2 i = floor(p), f = frac(p); f = f * f * (3 - 2 * f);
    return lerp(lerp(h(i), h(i + float2(1, 0)), f.x), lerp(h(i + float2(0, 1)), h(i + 1), f.x), f.y); }
} f;
float2 p = W.xy + 20000;
float big = f.n(p / 95) * .65 + f.n(p / 38) * .35;
float near = saturate(1 - D / 3500);
float2 q = p + 22 * float2(f.n(p / 60), f.n(p / 60 + 7));
float blade = f.n(float2(q.x / 3.2, q.y / 15)) * f.n(p / 52 + 3);
float3 c = C * (1 + .26 * (smoothstep(.42, .56, big) - .5));
c *= 1 + .42 * near * smoothstep(.40, .52, blade);
c *= 1 - .22 * near * smoothstep(.62, .70, f.n(float2(q.y / 4, q.x / 13) + 50));
return c;""")
mel.connect_material_expressions(vertex_colour(m), "", paint, "C")
mel.connect_material_expressions(mel.create_material_expression(m, unreal.MaterialExpressionWorldPosition, -700, 200), "", paint, "W")
mel.connect_material_expressions(mel.create_material_expression(m, unreal.MaterialExpressionPixelDepth, -700, 300), "", paint, "D")
mel.connect_material_property(paint, "", P.MP_BASE_COLOR)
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

def picture(path, folder, ui):
    old = folder + "/" + os.path.splitext(os.path.basename(path))[0]
    if lib.does_asset_exist(old):
        lib.delete_asset(old)
    t = unreal.AssetImportTask()
    t.filename = path
    t.destination_path = folder
    t.automated = t.save = t.replace_existing = True
    tools.import_asset_tasks([t])
    asset = unreal.load_asset(folder + "/" + os.path.splitext(os.path.basename(path))[0])
    if ui:
        asset.set_editor_property("compression_settings", unreal.TextureCompressionSettings.TC_EDITOR_ICON)
        asset.set_editor_property("mip_gen_settings", unreal.TextureMipGenSettings.TMGS_NO_MIPMAPS)
        asset.set_editor_property("lod_group", unreal.TextureGroup.TEXTUREGROUP_UI)
        asset.set_editor_property("never_stream", True)
    else:
        # Keeps leaves as full in the distance as they are close by.
        asset.set_editor_property("do_scale_mips_for_alpha_coverage", True)
        asset.set_editor_property("alpha_coverage_thresholds", unreal.Vector4(0, 0, 0, .4))
    lib.save_loaded_asset(asset)
    return asset


if lib.does_asset_exist("/Game/Art/M_Leaves"):
    lib.delete_asset("/Game/Art/M_Leaves")   # it holds on to the leaf picture
leaves = None
for png in glob.glob(os.path.join(os.environ["HUNT_PICTURES"], "*.png")):
    is_leaves = os.path.basename(png) == "T_Leaves.png"
    asset = picture(png, "/Game/Art" if is_leaves else "/Game/UI", not is_leaves)
    leaves = asset if is_leaves else leaves

m = material("M_Leaves")
m.set_editor_property("blend_mode", unreal.BlendMode.BLEND_MASKED)
m.set_editor_property("shading_model", unreal.MaterialShadingModel.MSM_TWO_SIDED_FOLIAGE)
m.set_editor_property("two_sided", True)
m.set_editor_property("opacity_mask_clip_value", .4)
tex = mel.create_material_expression(m, unreal.MaterialExpressionTextureSample, -900, -250)
tex.set_editor_property("texture", leaves)
colour = mel.create_material_expression(m, unreal.MaterialExpressionMultiply, -250, -100)
mel.connect_material_expressions(tex, "RGB", colour, "A")
mel.connect_material_expressions(vertex_colour(m), "", colour, "B")
mel.connect_material_property(colour, "", P.MP_BASE_COLOR)
# Leaves right in front of the camera dissolve, so they never block the view.
near = mel.create_material_expression(m, unreal.MaterialExpressionCustom, -500, -350)
inputs = []
for name in ("A", "D"):
    i = unreal.CustomInput()
    i.set_editor_property("input_name", name)
    inputs.append(i)
near.set_editor_property("inputs", inputs)
near.set_editor_property("output_type", unreal.CustomMaterialOutputType.CMOT_FLOAT1)
near.set_editor_property("code", """float n = frac(52.9829189 * frac(dot(Parameters.SvPosition.xy, float2(.06711056, .00583715))));
return A * step(n, saturate((D - 70) / 170));""")
mel.connect_material_expressions(tex, "A", near, "A")
mel.connect_material_expressions(mel.create_material_expression(m, unreal.MaterialExpressionPixelDepth, -800, -400), "", near, "D")
mel.connect_material_property(near, "", P.MP_OPACITY_MASK)
through = mel.create_material_expression(m, unreal.MaterialExpressionMultiply, -100, 150)
through.set_editor_property("const_b", .55)
mel.connect_material_expressions(colour, "", through, "A")
mel.connect_material_property(through, "", P.MP_SUBSURFACE_COLOR)
constant(m, .9, P.MP_ROUGHNESS)
constant(m, .1, P.MP_SPECULAR)
# Both sides of a leaf use the round shape of the plant for light.
side = mel.create_material_expression(m, unreal.MaterialExpressionTwoSidedSign, -500, 500)
flat = mel.create_material_expression(m, unreal.MaterialExpressionConstant2Vector, -500, 420)
normal = mel.create_material_expression(m, unreal.MaterialExpressionAppendVector, -300, 450)
mel.connect_material_expressions(flat, "", normal, "A")
mel.connect_material_expressions(side, "", normal, "B")
mel.connect_material_property(normal, "", P.MP_NORMAL)
# Wind
wind = mel.create_material_expression(m, unreal.MaterialExpressionCustom, -300, 700)
inputs = []
for name in ("T", "W", "A"):
    i = unreal.CustomInput()
    i.set_editor_property("input_name", name)
    inputs.append(i)
wind.set_editor_property("inputs", inputs)
wind.set_editor_property("output_type", unreal.CustomMaterialOutputType.CMOT_FLOAT3)
wind.set_editor_property("code", """float slow = sin(T * 1.3 + W.x * .0017 + W.y * .0011);
float quick = sin(T * 3.7 + W.x * .021 + W.z * .017) + .6 * sin(T * 5.3 + W.y * .027);
return float3(slow * 7 + quick * 2.6, slow * 4 - quick * 2.2, quick * 1.8) * A;""")
mel.connect_material_expressions(mel.create_material_expression(m, unreal.MaterialExpressionTime, -600, 650), "", wind, "T")
mel.connect_material_expressions(mel.create_material_expression(m, unreal.MaterialExpressionWorldPosition, -600, 720), "", wind, "W")
vc = mel.create_material_expression(m, unreal.MaterialExpressionVertexColor, -600, 850)
mel.connect_material_expressions(vc, "A", wind, "A")
unreal.HuntArt.connect_wind(m, wind)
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
