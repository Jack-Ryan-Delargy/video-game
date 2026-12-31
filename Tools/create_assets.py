"""Creates the binary assets the game needs: materials, pictures, sounds and the maps. Run by the Unreal editor.

HUNT_SOUNDS and HUNT_PICTURES are the folders that make_sounds.py, make_leaves.py and make_ui.py wrote to.
"""
import glob, os
import unreal

tools = unreal.AssetToolsHelpers.get_asset_tools()
lib = unreal.EditorAssetLibrary
mel = unreal.MaterialEditingLibrary
P = unreal.MaterialProperty


ONLY = [n for n in os.environ.get("HUNT_ONLY", "").split(",") if n]   # to redo a few materials quickly


def material(name):
    if ONLY and name not in ONLY:
        return tools.create_asset("Unused_" + name, "/Game/Temp", unreal.Material, unreal.MaterialFactoryNew())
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


def custom(m, names, floats, x, y, code):
    e = mel.create_material_expression(m, unreal.MaterialExpressionCustom, x, y)
    inputs = []
    for name in names:
        i = unreal.CustomInput()
        i.set_editor_property("input_name", name)
        inputs.append(i)
    e.set_editor_property("inputs", inputs)
    e.set_editor_property("output_type", {1: unreal.CustomMaterialOutputType.CMOT_FLOAT1, 3: unreal.CustomMaterialOutputType.CMOT_FLOAT3}[floats])
    e.set_editor_property("code", code)
    return e


def finish(m):
    if m.get_name().startswith("Unused_"):
        return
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

# Painted bark and stone, with a relief that catches the light. "height" is 0 in the cracks and 1 on top.
NOISE = """struct F {
  float h(float3 p) { p = frac(p * float3(.1031, .1030, .0973)); p += dot(p, p.yzx + 33.33); return frac((p.x + p.y) * p.z); }
  float n(float3 p) { float3 i = floor(p), f = frac(p); f = f * f * (3 - 2 * f); float2 e = float2(0, 1);
    return lerp(lerp(lerp(h(i), h(i + e.yxx), f.x), lerp(h(i + e.xyx), h(i + e.yyx), f.x), f.y),
      lerp(lerp(h(i + e.xxy), h(i + e.yxy), f.x), lerp(h(i + e.xyy), h(i + 1), f.x), f.y), f.z); }
} f;
float3 p = W + 20000;
float near = saturate(1 - D / FAR);
"""
BARK = """float2 round = normalize(N.xy + 1e-4);
float3 q = float3(round * 5.5 + 40, p.z / 95) + .35 * f.n(float3(round * 3 + 9, p.z / 40));
float ridge = abs(f.n(q) - .5) * 2;
float fine = f.n(float3(round * 17 + 70, p.z / 26));
float height = saturate(smoothstep(.02, .34, ridge) * .8 + fine * .35);
"""
STONE = """float big = f.n(p / float3(46, 46, 20) + 2 * f.n(p / 70));
float chip = smoothstep(.36, .5, f.n(p / 15 + 11));
float height = saturate(big * .6 + chip * .28 + f.n(p / 5) * .16);
"""
RELIEF = """float3 dx = ddx(W), dy = ddy(W), n = normalize(N);
float3 rx = cross(dy, n), ry = cross(n, dx);
float det = dot(dx, rx), hx = ddx(height) * DEEP * near, hy = ddy(height) * DEEP * near;
float3 slope = sign(det) * (hx * rx + hy * ry) * smoothstep(.12, .4, abs(dot(n, Parameters.CameraVector)));   // calm at the edges
return normalize(max(abs(det), 1e-5) * n - slope);"""


def rough(m, relief):
    """The relief is only worth its time on a good PC. On low graphics the surface is smooth, in the same colours."""
    pick = mel.create_material_expression(m, unreal.MaterialExpressionQualitySwitch, 0, 400)
    mel.connect_material_expressions(relief, "", pick, "Default")
    mel.connect_material_expressions(mel.create_material_expression(m, unreal.MaterialExpressionVertexNormalWS, -200, 700), "", pick, "Low")
    mel.connect_material_property(pick, "", P.MP_NORMAL)


for name, shape, far, deep, paint in (
        ("M_Bark", BARK, "4200", "3.2", "c *= lerp(1, lerp(.5, 1.2, height), near * .85 + .15); c = lerp(c, c * float3(1.1, 1.02, .9), fine * near);"),
        ("M_Stone", STONE, "4200", "2.2", "c *= lerp(1, lerp(.62, 1.16, height), near * .8 + .2);")):
    m = material(name)
    m.set_editor_property("tangent_space_normal", False)
    start = NOISE.replace("FAR", far) + shape
    colour = custom(m, ("C", "W", "N", "D"), 3, -200, 0, start + "float3 c = C; " + paint + " return c;")
    relief = custom(m, ("W", "N", "D"), 3, -200, 400, start + RELIEF.replace("DEEP", deep))
    mel.connect_material_expressions(vertex_colour(m), "", colour, "C")
    where = mel.create_material_expression(m, unreal.MaterialExpressionWorldPosition, -700, 200)
    facing = mel.create_material_expression(m, unreal.MaterialExpressionVertexNormalWS, -700, 300)
    depth = mel.create_material_expression(m, unreal.MaterialExpressionPixelDepth, -700, 400)
    for e in (colour, relief):
        for source, pin in ((where, "W"), (facing, "N"), (depth, "D")):
            mel.connect_material_expressions(source, "", e, pin)
    mel.connect_material_property(colour, "", P.MP_BASE_COLOR)
    rough(m, relief)
    constant(m, .9, P.MP_ROUGHNESS)
    constant(m, .2, P.MP_SPECULAR)
    finish(m)
# The same, with soft brush strokes and small blades of colour painted over the ground.
m = material("M_Ground")
m.set_editor_property("tangent_space_normal", False)
paint = mel.create_material_expression(m, unreal.MaterialExpressionCustom, -200, 0)
inputs = []
for name in ("C", "W", "D", "N"):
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
float steep = smoothstep(.3, .55, 1 - N.z);
c *= lerp(1, lerp(.66, 1.2, STEEPHEIGHT), steep * saturate(1.15 - D / 4200));
return c;""".replace("STEEPHEIGHT", "saturate((f.n(float2(W.x + W.y * .7, W.z * 1.6) / 40 + 300) * .6 + f.n(float2(W.x - W.y, W.z * 2) / 13 + 300) * .4) * 1.4 - .2)"))
mel.connect_material_expressions(vertex_colour(m), "", paint, "C")
mel.connect_material_expressions(mel.create_material_expression(m, unreal.MaterialExpressionWorldPosition, -700, 200), "", paint, "W")
mel.connect_material_expressions(mel.create_material_expression(m, unreal.MaterialExpressionPixelDepth, -700, 300), "", paint, "D")
facing = mel.create_material_expression(m, unreal.MaterialExpressionVertexNormalWS, -700, 400)
mel.connect_material_expressions(facing, "", paint, "N")
mel.connect_material_property(paint, "", P.MP_BASE_COLOR)
# Cliffs and cave walls are rough stone, flat ground only a little uneven.
relief = custom(m, ("W", "N", "D"), 3, -200, 400, NOISE.replace("FAR", "4200") + STONE +
    "float steep = smoothstep(.3, .55, 1 - N.z); height = lerp(f.n(p / 11) * .3, height, steep);" + RELIEF.replace("DEEP", "3"))
mel.connect_material_expressions(facing, "", relief, "N")
mel.connect_material_expressions(mel.create_material_expression(m, unreal.MaterialExpressionWorldPosition, -700, 500), "", relief, "W")
mel.connect_material_expressions(mel.create_material_expression(m, unreal.MaterialExpressionPixelDepth, -700, 600), "", relief, "D")
rough(m, relief)
constant(m, .95, P.MP_ROUGHNESS)
constant(m, .15, P.MP_SPECULAR)
finish(m)
if ONLY and set(ONLY) <= {"M_LowPoly", "M_Ground", "M_Bark", "M_Stone"}:
    raise SystemExit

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
own = custom(m, ("C", "R"), 3, -380, 0, "return R > 0 ? C * (1 + float3(.3, .16, .1) * (R - .5)) : C;")   # no two plants have quite the same colour
mel.connect_material_expressions(vertex_colour(m), "", own, "C")
mel.connect_material_expressions(mel.create_material_expression(m, unreal.MaterialExpressionPerInstanceRandom, -700, 120), "", own, "R")
mel.connect_material_expressions(own, "", colour, "B")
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
through.set_editor_property("const_b", .8)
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
c = mel.create_material_expression(m, unreal.MaterialExpressionVectorParameter, -700, 0)
c.set_editor_property("parameter_name", "Colour")
c.set_editor_property("default_value", unreal.LinearColor(.05, .16, .19, 1))
# Slow painted ripples.
ripple = custom(m, ("C", "W", "T", "D", "U", "Weed"), 3, -300, 0, """struct F {
  float h(float2 p) { p = frac(p * float2(.1031, .1030)); p += dot(p, p.yx + 33.33); return frac((p.x + p.y) * p.x); }
  float n(float2 p) { float2 i = floor(p), f = frac(p); f = f * f * (3 - 2 * f);
    return lerp(lerp(h(i), h(i + float2(1, 0)), f.x), lerp(h(i + float2(0, 1)), h(i + 1), f.x), f.y); }
} f;
float2 p = W.xy + 20000;
p += 14 * float2(f.n(p / 45), f.n(p / 45 + 9));
float a = f.n(p / 74 + T * .11) + f.n(p / 52 - float2(T * .13, T * .07));
float near = saturate(1 - D / 5200);
float broken = smoothstep(.35, .7, f.n(p / 210 + T * .03));
float lines = smoothstep(.04, .012, abs(a - 1)) * near * broken;
// How deep it is here: pale at the edge, dark in the middle, and a line of foam that comes and goes.
float deep = U.x;
float3 c = lerp(C.rgb * 1.9 + float3(.03, .026, .012), C.rgb * .72, smoothstep(0, 85, deep));
c *= 1 + .3 * (f.n(p / 340) - .5);
c += lines * (C.rgb * .7 + .02);
float edge = 5 + 4 * sin(T * .8 + f.n(p / 160) * 9) + 7 * f.n(p / 28);
c = lerp(c, C.rgb * 2.2 + .16, .6 * smoothstep(edge, edge - 3, deep) * near);
// Duckweed: small green dots that gather in patches.
float2 g = p / 9; float2 cell = floor(g);
float dots = step(length(frac(g) - .5), .22 + .26 * f.h(cell)) * step(1 - Weed * smoothstep(.46, .72, f.n(p / 260 + 4)), f.h(cell + 3));
c = lerp(c, float3(.12, .2, .035) * (.7 + .7 * f.h(cell + 11)), dots * saturate(1 - D / 4200));
return c;""")
uv = mel.create_material_expression(m, unreal.MaterialExpressionTextureCoordinate, -700, 500)
mel.connect_material_expressions(uv, "", ripple, "U")
weed = mel.create_material_expression(m, unreal.MaterialExpressionScalarParameter, -700, 600)
weed.set_editor_property("parameter_name", "Weed")
weed.set_editor_property("default_value", 0)
mel.connect_material_expressions(weed, "", ripple, "Weed")
mel.connect_material_expressions(c, "", ripple, "C")
mel.connect_material_expressions(mel.create_material_expression(m, unreal.MaterialExpressionWorldPosition, -700, 200), "", ripple, "W")
mel.connect_material_expressions(mel.create_material_expression(m, unreal.MaterialExpressionTime, -700, 300), "", ripple, "T")
mel.connect_material_expressions(mel.create_material_expression(m, unreal.MaterialExpressionPixelDepth, -700, 400), "", ripple, "D")
mel.connect_material_property(ripple, "", P.MP_BASE_COLOR)
constant(m, .18, P.MP_ROUGHNESS)
shine = mel.create_material_expression(m, unreal.MaterialExpressionScalarParameter, -300, 400)
shine.set_editor_property("parameter_name", "Shine")
shine.set_editor_property("default_value", .5)
mel.connect_material_property(shine, "", P.MP_SPECULAR)
finish(m)

# Painted clouds on a dome around the map.
m = material("M_Clouds")
m.set_editor_property("shading_model", unreal.MaterialShadingModel.MSM_UNLIT)
m.set_editor_property("blend_mode", unreal.BlendMode.BLEND_TRANSLUCENT)
m.set_editor_property("two_sided", True)
puffs = """struct F {
  float h(float2 p) { p = frac(p * float2(.1031, .1030)); p += dot(p, p.yx + 33.33); return frac((p.x + p.y) * p.x); }
  float n(float2 p) { float2 i = floor(p), f = frac(p); f = f * f * (3 - 2 * f);
    return lerp(lerp(h(i), h(i + float2(1, 0)), f.x), lerp(h(i + float2(0, 1)), h(i + 1), f.x), f.y); }
  float c(float2 p) { return n(p) * .55 + n(p * 2.3 + 5) * .27 + n(p * 5.1 + 9) * .18; }
} f;
float3 d = normalize(W);
float2 p = d.xy / (max(d.z, 0) + .34) * 1.9 + 50 + T * .006;
float body = f.c(p);
"""
where = mel.create_material_expression(m, unreal.MaterialExpressionVertexNormalWS, -900, 0)
time = mel.create_material_expression(m, unreal.MaterialExpressionTime, -900, 100)
for name, start, y in (("Light", (1, .97, .9, 1), 200), ("Shade", (.5, .56, .68, 1), 350)):
    e = mel.create_material_expression(m, unreal.MaterialExpressionVectorParameter, -900, y)
    e.set_editor_property("parameter_name", name)
    e.set_editor_property("default_value", unreal.LinearColor(*start))
    if name == "Light": light = e
    else: shade = e
much = mel.create_material_expression(m, unreal.MaterialExpressionScalarParameter, -900, 500)
much.set_editor_property("parameter_name", "Much")
much.set_editor_property("default_value", .5)
paint = custom(m, ("W", "T", "L", "S"), 3, -400, 0, puffs + "return lerp(S.rgb, L.rgb, smoothstep(-.05, .06, body - f.c(p + float2(.16, .12))));")
cover = custom(m, ("W", "T", "M"), 1, -400, 300, puffs + "return smoothstep(0, .07, body - lerp(.8, .36, M)) * smoothstep(.02, .16, d.z) * .92 * step(.001, M);")
for e in (paint, cover):
    mel.connect_material_expressions(where, "", e, "W")
    mel.connect_material_expressions(time, "", e, "T")
mel.connect_material_expressions(light, "", paint, "L")
mel.connect_material_expressions(shade, "", paint, "S")
mel.connect_material_expressions(much, "", cover, "M")
mel.connect_material_property(paint, "", P.MP_EMISSIVE_COLOR)
mel.connect_material_property(cover, "", P.MP_OPACITY)
finish(m)

# Lava: dark crusts that drift on something very bright.
m = material("M_Lava")
m.set_editor_property("shading_model", unreal.MaterialShadingModel.MSM_UNLIT)
lava = custom(m, ("W", "T"), 3, -300, 0, """struct F {
  float2 h(float2 p) { p = float2(dot(p, float2(127.1, 311.7)), dot(p, float2(269.5, 183.3))); return frac(sin(p) * 43758.5453); }
  float n(float2 p) { float2 i = floor(p), f = frac(p); f = f * f * (3 - 2 * f);
    return lerp(lerp(h(i).x, h(i + float2(1, 0)).x, f.x), lerp(h(i + float2(0, 1)).x, h(i + 1).x, f.x), f.y); }
  float edge(float2 p) { float2 i = floor(p), f = frac(p); float a = 8, b = 8;
    for (int y = -1; y <= 1; ++y) for (int x = -1; x <= 1; ++x) { float2 g = float2(x, y); float d = length(g + h(i + g) - f); if (d < a) { b = a; a = d; } else if (d < b) b = d; }
    return b - a; }
} f;
float2 p = W.xy + 20000;
float2 q = p / 150 + float2(-T * .16, 0) + .55 * float2(f.n(p / 130 + T * .1), f.n(p / 110 - T * .08));
float gap = f.edge(q), cool = f.n(p / 420 + float2(-T * .07, 3));
float crust = smoothstep(.09, .24, gap) * smoothstep(.12, .4, cool + .25 * f.n(p / 60));
float heat = .75 + .5 * f.n(p / 75 + T * .35) + .15 * sin(T * 1.7 + W.x * .004);
float3 hot = lerp(float3(1.15, .12, .008), float3(1.9, .5, .045), smoothstep(.7, 1.15, heat)) * heat;
return lerp(hot, float3(.05, .012, .008) * (1 + smoothstep(.45, .2, gap) * 3), crust * .94);""")
mel.connect_material_expressions(mel.create_material_expression(m, unreal.MaterialExpressionWorldPosition, -700, 200), "", lava, "W")
mel.connect_material_expressions(mel.create_material_expression(m, unreal.MaterialExpressionTime, -700, 300), "", lava, "T")
mel.connect_material_property(lava, "", P.MP_EMISSIVE_COLOR)
finish(m)

# See-through ice: clear in the middle, white at the edges and along cracks. Steam is the opposite: thick in the middle.
for name in ("M_Ice", "M_Steam"):
    m = material(name)
    ice = name == "M_Ice"
    m.set_editor_property("blend_mode", unreal.BlendMode.BLEND_TRANSLUCENT)
    m.set_editor_property("shading_model", unreal.MaterialShadingModel.MSM_UNLIT)
    code = """struct F {
  float2 h(float2 p) { p = float2(dot(p, float2(127.1, 311.7)), dot(p, float2(269.5, 183.3))); return frac(sin(p) * 43758.5453); }
  float edge(float2 p) { float2 i = floor(p), f = frac(p); float a = 8, b = 8;
    for (int y = -1; y <= 1; ++y) for (int x = -1; x <= 1; ++x) { float2 g = float2(x, y); float d = length(g + h(i + g) - f); if (d < a) { b = a; a = d; } else if (d < b) b = d; }
    return b - a; }
} f;
float3 q = (W - O) / 95;
float crack = 1 - smoothstep(.015, .06, min(f.edge(q.xz + q.y * .6 + 20), f.edge(q.yz * .9 + q.x * .5 + 40)));
float rim = pow(1 - saturate(abs(dot(N, V))), 2.2);
float white = saturate(rim * .95 + crack * .6);
""" if ice else ""
    names = ("W", "O", "N", "V") if ice else ("N", "V")
    look = custom(m, names, 3, -300, 0, code + ("return lerp(float3(.16, .5, .85), float3(.85, .96, 1), white);" if ice else "return float3(.8, .84, .88);"))
    clear = custom(m, names, 1, -300, 400, code + ("return .13 + .6 * white;" if ice else "return .62 * pow(saturate(dot(N, V)), 1.6);"))
    for e in (look, clear):
        if ice:
            mel.connect_material_expressions(mel.create_material_expression(m, unreal.MaterialExpressionWorldPosition, -700, 0), "", e, "W")
            mel.connect_material_expressions(mel.create_material_expression(m, unreal.MaterialExpressionObjectPositionWS, -700, 100), "", e, "O")
        mel.connect_material_expressions(mel.create_material_expression(m, unreal.MaterialExpressionPixelNormalWS, -700, 200), "", e, "N")
        mel.connect_material_expressions(mel.create_material_expression(m, unreal.MaterialExpressionCameraVectorWS, -700, 300), "", e, "V")
    mel.connect_material_property(look, "", P.MP_EMISSIVE_COLOR)
    mel.connect_material_property(clear, "", P.MP_OPACITY)
    finish(m)

# Snowflakes: each is moved whole by the wind, and comes back on the other side of a box around the camera.
m = material("M_Snow")
m.set_editor_property("shading_model", unreal.MaterialShadingModel.MSM_UNLIT)
m.set_editor_property("two_sided", True)
white = mel.create_material_expression(m, unreal.MaterialExpressionVectorParameter, -300, 0)
white.set_editor_property("parameter_name", "Colour")
white.set_editor_property("default_value", unreal.LinearColor(.86, .9, 1, 1))
mel.connect_material_property(white, "", P.MP_EMISSIVE_COLOR)
blow = custom(m, ("T", "C", "O", "X", "Wind", "Size"), 3, -300, 400, """float S = 1800;
float3 rel = X - O - (C * S - S / 2);
float3 sway = float3(sin(T * 1.7 + C.x * 40), cos(T * 1.3 + C.y * 40), 0) * 14;
float3 w = frac(C + (Wind * T + sway - O) / S) * S - S / 2;
return w + rel * Size - (X - O);""")
wind = mel.create_material_expression(m, unreal.MaterialExpressionVectorParameter, -700, 800)
wind.set_editor_property("parameter_name", "Wind")
size = mel.create_material_expression(m, unreal.MaterialExpressionScalarParameter, -700, 950)
size.set_editor_property("parameter_name", "Size")
place = mel.create_material_expression(m, unreal.MaterialExpressionWorldPosition, -700, 700)
place.set_editor_property("world_position_shader_offset", unreal.WorldPositionIncludedOffsets.WPT_EXCLUDE_ALL_SHADER_OFFSETS)
mel.connect_material_expressions(mel.create_material_expression(m, unreal.MaterialExpressionTime, -700, 400), "", blow, "T")
mel.connect_material_expressions(mel.create_material_expression(m, unreal.MaterialExpressionVertexColor, -700, 500), "", blow, "C")
mel.connect_material_expressions(mel.create_material_expression(m, unreal.MaterialExpressionObjectPositionWS, -700, 600), "", blow, "O")
mel.connect_material_expressions(place, "", blow, "X")
mel.connect_material_expressions(wind, "", blow, "Wind")
mel.connect_material_expressions(size, "", blow, "Size")
unreal.HuntArt.connect_wind(m, blow)
mel.recompile_material(m)
lib.save_loaded_asset(m)

for wav in glob.glob(os.path.join(os.environ["HUNT_SOUNDS"], "*.wav")):
    t = unreal.AssetImportTask()
    t.filename = wav
    t.destination_path = "/Game/Sounds"
    t.automated = t.save = t.replace_existing = True
    tools.import_asset_tasks([t])

levels = unreal.EditorLevelLibrary
for name, mode in [(n, "HuntGameMode") for n in ("Forest", "Savanna", "Mountain", "Swamp", "Jungle", "Ruins", "Burrow")] + [("MainMenu", "MenuGameMode")]:
    path = "/Game/Maps/" + name
    if lib.does_asset_exist(path):
        levels.load_level(path)
        for a in levels.get_all_level_actors():
            if a.get_class().get_name() == "WildWorld":
                levels.destroy_actor(a)
    else:
        levels.new_level(path)
    levels.spawn_actor_from_class(unreal.load_class(None, "/Script/HuntGame.WildWorld"), unreal.Vector(0, 0, 0))
    world = levels.get_editor_world()
    world.get_world_settings().set_editor_property("default_game_mode", unreal.load_class(None, "/Script/HuntGame." + mode))
    levels.save_current_level()
unreal.log("HUNT ASSETS DONE")
