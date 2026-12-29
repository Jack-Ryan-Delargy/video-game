"""Draws every picture in the menus and the in-game display.

Usage: python make_ui.py <output folder> <Roboto-Black.ttf> [picture of the forest for the loading screen]
Pictures of the maps, if there are any, are read from <output folder>/maps/<map>.png
Everything is drawn large and shrunk, so edges are smooth. Icons are white and get their colour in the game.
"""
import math, random, sys
import numpy as np
from PIL import Image, ImageDraw, ImageFilter, ImageFont
from scipy.ndimage import distance_transform_edt, gaussian_filter

OUT, FONT = sys.argv[1], sys.argv[2]
rnd = random.Random(4)
INK = (43, 26, 18)
WOOD, WOOD_LIGHT, WOOD_DARK = (96, 60, 38), (134, 88, 54), (70, 42, 27)
CREAM, ORANGE, GREEN = (255, 240, 212), (240, 112, 34), (142, 200, 82)


def save(im, name, size=None):
    if size:
        im = im.resize(size, Image.Resampling.LANCZOS)
    # Colour under see-through edges matches the edge, so nothing gets a dark or white rim.
    a = np.asarray(im.convert("RGBA")).copy()
    solid = a[..., 3] > 8
    if solid.any() and not solid.all():
        near = distance_transform_edt(~solid, return_distances=False, return_indices=True)
        a[..., :3] = a[..., :3][near[0], near[1]]
    Image.fromarray(a).save(f"{OUT}/{name}.png")


def layer(mask, colour):
    im = Image.new("RGBA", mask.size, colour + (0,))
    im.putalpha(mask)
    return im


def grow(mask, r):
    """Makes a shape fatter (or thinner) by r pixels, with round corners."""
    m = np.asarray(mask) > 127
    d = distance_transform_edt(~m) - distance_transform_edt(m)
    return Image.fromarray((np.clip(r - d + .5, 0, 1) * 255).astype(np.uint8))


def rounded(size, box, r):
    m = Image.new("L", size, 0)
    ImageDraw.Draw(m).rounded_rectangle(box, r, fill=255)
    return m


def wood(size, base, seed):
    """Planks with a little painted grain."""
    r = random.Random(seed)
    w, h = size
    im = Image.new("RGB", size, base)
    d = ImageDraw.Draw(im, "RGBA")
    for _ in range(int(h / 9)):
        y, x, long = r.uniform(0, h), r.uniform(-w * .2, w), r.uniform(w * .15, w * .6)
        points = [(x + long * t / 8, y + math.sin(t * .8 + y) * h * .006) for t in range(9)]
        d.line(points, fill=(30, 14, 6, r.randint(14, 34)) if r.random() < .6 else (255, 214, 160, r.randint(8, 20)), width=max(2, int(h * .006)))
    return im


def board(name, size, radius, base, rim, final, seed, gloss=True):
    """A wooden board that can be stretched: the corners stay as they are."""
    w, h = size
    im = Image.new("RGBA", size, INK + (0,))
    pad = int(min(size) * .03)
    shadow = rounded(size, (pad, pad + pad, w - pad, h - pad // 2), radius).filter(ImageFilter.GaussianBlur(pad * .4))
    im.alpha_composite(layer(shadow.point(lambda v: int(v * .5)), (10, 5, 2)))
    outer = rounded(size, (pad, pad, w - pad, h - pad * 2), radius)
    im.alpha_composite(layer(outer, INK))
    k = int(min(size) * .022)
    edge = rounded(size, (pad + k, pad + k, w - pad - k, h - pad * 2 - k), radius - k)
    im.alpha_composite(layer(edge, rim))
    k2 = k + int(min(size) * .035)
    face = wood(size, base, seed).convert("RGBA")
    inner = rounded(size, (pad + k2, pad + k2, w - pad - k2, h - pad * 2 - k2), max(4, radius - k2))
    face.putalpha(inner)
    im.alpha_composite(face)
    if gloss:
        top = Image.new("L", size, 0)
        ImageDraw.Draw(top).rounded_rectangle((pad + k2, pad + k2, w - pad - k2, h * .42), max(4, radius - k2), fill=26)
        im.alpha_composite(layer(top, (255, 236, 200)))
    save(im, name, final)


board("T_Panel", (1024, 1024), 150, (58, 36, 25), WOOD_LIGHT, (256, 256), 1, gloss=False)
board("T_Button", (1024, 512), 170, (214, 94, 30), (255, 160, 70), (256, 128), 2)
board("T_ButtonHover", (1024, 512), 170, (240, 122, 40), (255, 204, 110), (256, 128), 2)
board("T_ButtonDown", (1024, 512), 170, (176, 72, 22), (226, 130, 54), (256, 128), 2)
board("T_Key", (512, 512), 120, (250, 236, 208), (255, 252, 240), (96, 96), 3, gloss=False)

# A soft dark pill behind lines of text, a pill-shaped bar frame, and its filling
m = rounded((512, 256), (8, 8, 504, 248), 120)
save(layer(m.point(lambda v: int(v * .62)), (28, 17, 12)), "T_Pill", (128, 64))
im = layer(m, INK)
im.alpha_composite(layer(rounded((512, 256), (36, 36, 476, 220), 92), (74, 50, 38)))
save(im, "T_BarFrame", (128, 64))
bar = layer(m, (255, 255, 255))
shade = Image.new("L", (512, 256), 0); ImageDraw.Draw(shade).rounded_rectangle((40, 150, 472, 236), 50, fill=46)
bar.alpha_composite(layer(shade, (0, 0, 0)))
save(bar, "T_BarFill", (128, 64))
save(layer(Image.fromarray((np.clip(1 - np.hypot(*np.mgrid[-1:1:256j, -1:1:256j]), 0, 1) ** 1.6 * 255).astype(np.uint8)), (0, 0, 0)), "T_Soft")

# Round badge
c = Image.new("L", (512, 512), 0); ImageDraw.Draw(c).ellipse((16, 16, 496, 496), fill=255)
im = layer(c, INK); im.alpha_composite(layer(grow(c, -16), (255, 255, 255))); im.alpha_composite(layer(grow(c, -48), (60, 38, 27)))
save(im, "T_Badge", (128, 128))


# ---- Icons, on a 100 x 100 grid
N = 512


class Icon:
    def __init__(self):
        self.m = Image.new("L", (N, N), 0)
        self.d = ImageDraw.Draw(self.m)

    def s(self, pts): return [(x * N / 100, y * N / 100) for x, y in pts]
    def poly(self, *pts, on=255): self.d.polygon(self.s(pts), fill=on); return self
    def dot(self, x, y, r, ry=None, on=255): ry = ry or r; self.d.ellipse(self.s([(x - r, y - ry), (x + r, y + ry)]), fill=on); return self

    def line(self, *pts, w=6, on=255):
        self.d.line(self.s(pts), fill=on, width=int(w * N / 100), joint="curve")
        for x, y in pts: self.dot(x, y, w / 2, on=on)
        return self

    def box(self, x0, y0, x1, y1, r=4, on=255): self.d.rounded_rectangle(self.s([(x0, y0), (x1, y1)]), r * N / 100, fill=on); return self
    def arc(self, x, y, r, a, b, w=6): self.d.arc(self.s([(x - r, y - r), (x + r, y + r)]), a, b, fill=255, width=int(w * N / 100)); return self


def deer(i, x=0, y=0, k=1.0):
    P = lambda *p: [(x + a * k, y + b * k) for a, b in p]
    for s in (-1, 1):
        X = lambda v: 50 + s * v
        i.line(*P((X(8), 40), (X(17), 24), (X(12), 6)), w=5 * k).line(*P((X(16), 27), (X(30), 18), (X(32), 6)), w=5 * k)
        i.poly(*P((X(12), 44), (X(38), 34), (X(33), 48), (X(16), 54)))
    i.poly(*P((32, 44), (68, 44), (66, 64), (58, 88), (42, 88), (34, 64)))
    i.dot(*P((50, 86))[0], 9 * k)
    for s in (-1, 1): i.dot(*P((50 + s * 10, 58))[0], 3.4 * k, on=0)
    i.dot(*P((50, 86))[0], 4.6 * k, 3.4 * k, on=0)
    return i


icons = {}
icons["deer"] = deer(Icon())
i = Icon(); i.dot(50, 62, 44, 11); i.poly((28, 60), (32, 26), (44, 20), (50, 25), (57, 19), (68, 26), (72, 60)); i.line((30, 52), (70, 52), w=7, on=0); icons["hunter"] = i
i = Icon(); i.arc(50, 54, 38, 0, 360, 9); i.line((50, 54), (50, 32), w=7).line((50, 54), (65, 62), w=7).box(40, 4, 60, 13); icons["clock"] = i
i = Icon(); i.line((26, 74), (66, 34), w=11).poly((62, 28), (90, 10), (72, 38)).poly((30, 60), (6, 66), (14, 78), (22, 86), (34, 94), (40, 70)); i.line((14, 86), (30, 70), w=3, on=0); icons["dart"] = i
i = Icon()
for k in range(5): i.line((12 + k * 19, 12), (12 + k * 19, 88), w=4.5).line((12, 12 + k * 19), (88, 12 + k * 19), w=4.5)
for x, y in ((12, 12), (88, 12), (12, 88), (88, 88)): i.dot(x, y, 8)
icons["net"] = i
i = Icon()
for x, y, r in ((30, 58, 23), (52, 42, 27), (73, 58, 22), (50, 66, 24)): i.dot(x, y, r)
i.box(12, 66, 92, 84, 8); i.dot(41, 56, 5, on=0).dot(61, 56, 5, on=0); icons["bush"] = i
i = Icon()
for k in range(4): i.line((28, 88 - k * 15), (72, 80 - k * 15), w=6).line((72, 80 - k * 15), (28, 73 - k * 15), w=6)
i.poly((50, 2), (70, 24), (57, 24), (57, 32), (43, 32), (43, 24), (30, 24)); icons["bounce"] = i
i = Icon(); i.poly((14, 38), (34, 38), (66, 14), (66, 86), (34, 62), (14, 62)); i.line((78, 34), (92, 24), w=8).line((80, 50), (97, 50), w=8).line((78, 66), (92, 76), w=8); icons["taunt"] = i
i = Icon(); i.arc(50, 36, 22, 180, 360, 9); i.line((32, 36), (32, 50), w=9).line((68, 36), (68, 50), w=9).box(18, 46, 82, 92, 8).dot(50, 64, 7, on=0).box(47, 66, 53, 80, 2, on=0); icons["lock"] = i
i = Icon(); i.box(43, 60, 57, 96, 3)
for x, y, r in ((50, 26, 22), (28, 46, 20), (72, 46, 20), (50, 50, 22)): i.dot(x, y, r)
icons["tree"] = i
icons["star"] = Icon().poly(*[(50 + math.sin(k * math.pi / 5) * (46 if k % 2 == 0 else 20), 53 - math.cos(k * math.pi / 5) * (46 if k % 2 == 0 else 20)) for k in range(10)])
icons["bolt"] = Icon().poly((58, 4), (20, 56), (46, 56), (38, 96), (82, 40), (54, 40))
i = Icon()
for x, y in ((22, 40), (41, 22), (62, 22), (80, 40)): i.dot(x, y, 10, 13)
i.dot(51, 66, 24, 20); icons["paw"] = i
i = Icon(); i.poly(*[(50 + math.cos(t / 20 * math.pi) * 46 * (1 if t <= 20 else 1), 50 + math.sin(t / 20 * math.pi) * 26) for t in range(40)]); i.dot(50, 50, 17, on=0).dot(50, 50, 10); icons["eye"] = i
i = Icon(); i.arc(50, 50, 32, 0, 360, 8)
for a, b in (((50, 4), (50, 30)), ((50, 70), (50, 96)), ((4, 50), (30, 50)), ((70, 50), (96, 50))): i.line(a, b, w=8)
icons["aim"] = i
i = Icon()
for s in (-1, 1): i.dot(50 + s * 20, 34, 13).box(50 + s * 20 - 19, 52, 50 + s * 20 + 19, 90, 14)
icons["friends"] = i
# The other animals, and what they do
i = Icon()
for s in (-1, 1):
    X = lambda v: 50 + s * v
    i.poly((X(5), 40), (X(8), 6), (X(16), 0), (X(23), 10), (X(20), 44)).dot(X(16), 9, 7)
i.dot(50, 48, 24, 20).poly((30, 54), (70, 54), (62, 84), (38, 84)).dot(50, 82, 13, 12)
for s in (-1, 1): i.dot(50 + s * 12, 48, 4, on=0)
i.dot(50, 82, 6, 4, on=0); icons["kangaroo"] = i
i = Icon()
for s in (-1, 1):
    X = lambda v: 50 + s * v
    i.line((X(9), 36), (X(20), 12), (X(38), 10), (X(46), 28), (X(40), 42), w=9)
    i.poly((X(14), 44), (X(36), 46), (X(34), 56), (X(15), 56))
i.poly((32, 38), (68, 38), (64, 64), (58, 78), (42, 78), (36, 64)).dot(50, 38, 18, 10).poly((42, 76), (58, 76), (50, 99))
for s in (-1, 1): i.dot(50 + s * 10, 52, 3.6, on=0)
i.dot(50, 72, 5, 3, on=0); icons["goat"] = i
i = Icon()
for s in (-1, 1): i.dot(50 + s * 32, 26, 10)
i.dot(50, 50, 40, 36).dot(50, 66, 25, 20)
for s in (-1, 1):
    i.dot(50 + s * 17, 44, 4.6, on=0)
    for k in range(3): i.line((50 + s * 17, 66 + k * 5), (50 + s * 34, 62 + k * 9), w=2.4, on=0)
i.dot(50, 57, 9, 6, on=0).line((50, 60), (50, 70), w=2.6, on=0); icons["otter"] = i
i = Icon()
for s in (-1, 1): i.dot(50 + s * 38, 46, 13, 15)
i.dot(50, 46, 34, 36).dot(50, 70, 27, 20)
for s in (-1, 1): i.dot(50 + s * 12, 42, 5, 6.5, on=0).dot(50 + s * 4, 60, 2.2, on=0).dot(50 + s * 38, 46, 5, 7, on=0)
i.d.arc(i.s([(32, 54), (68, 82)]), 20, 160, fill=0, width=int(3.6 * N / 100)); icons["monkey"] = i
i = Icon(); i.poly((6, 32), (30, 14), (50, 40), (84, 44), (95, 56), (90, 68), (52, 68), (30, 58))
for k in range(3): i.line((60 + k * 12, 80 + k * 3), (82 + k * 5, 92 - k * 2), w=5) if k < 2 else None
i.line((78, 26), (92, 14), w=6).line((84, 36), (98, 32), w=6).line((68, 26), (72, 8), w=6); icons["kick"] = i
i = Icon()
i.line((56, 74), (30, 70), (16, 48), (26, 24), (50, 18), (66, 34), (58, 50), (44, 46), w=14)
i.line((74, 26), (96, 26), w=6).line((78, 46), (98, 46), w=6).line((74, 66), (96, 66), w=6); icons["ram"] = i
i = Icon(); i.dot(42, 50, 36, 22).poly((68, 50), (96, 24), (90, 50), (96, 76)).poly((34, 32), (52, 12), (62, 34)).dot(22, 44, 4.6, on=0)
i.d.arc(i.s([(16, 30), (48, 70)]), -60, 60, fill=0, width=int(3 * N / 100)); icons["fish"] = i
i = Icon(); i.dot(50, 80, 42, 15).dot(48, 60, 32, 14).dot(51, 42, 22, 12).poly((34, 40), (44, 24), (58, 6), (60, 22), (70, 38))
i.dot(38, 60, 4.4, 5.6, on=0).dot(60, 60, 4.4, 5.6, on=0); i.d.arc(i.s([(38, 66), (60, 86)]), 15, 165, fill=0, width=int(3.4 * N / 100)); icons["poop"] = i
i = Icon(); i.poly((8, 22), (34, 12), (34, 78), (8, 88)).poly((38, 12), (62, 22), (62, 88), (38, 78)).poly((66, 22), (92, 12), (92, 78), (66, 88)); icons["map"] = i
i = Icon(); i.line((10, 30), (36, 30), (62, 70), (80, 70), w=9).line((10, 70), (36, 70), (62, 30), (80, 30), w=9).poly((76, 14), (98, 30), (76, 46)).poly((76, 54), (98, 70), (76, 86)); icons["shuffle"] = i
i = Icon(); i.arc(50, 4, 60, 30, 150, 8).poly((92, 14), (98, 44), (74, 36)); icons["swing"] = i
i = Icon(); i.line((50, 8), (50, 60), w=12).poly((24, 54), (76, 54), (50, 94)); icons["drop"] = i
i = Icon(); i.dot(50, 50, 44).dot(50, 50, 33, on=0).dot(50, 50, 27); i.line((50, 34), (50, 66), w=9, on=0); icons["coin"] = i
i = Icon(); i.dot(36, 58, 30).box(36, 28, 94, 52, 5).dot(36, 58, 13, on=0).box(52, 24, 64, 34, 2, on=0); i.line((14, 20), (6, 8), w=6).line((30, 16), (28, 4), w=6); icons["whistle"] = i
i = Icon(); i.line((20, 30), (80, 70), w=8).line((80, 30), (20, 70), w=8).box(34, 36, 66, 64, 8).dot(50, 50, 8, on=0)
for x in (18, 82):
    for y in (28, 72): i.arc(x, y, 16, 0, 360, 7)
icons["drone"] = i
i = Icon(); i.dot(28, 62, 24).dot(54, 42, 28).dot(76, 64, 21).dot(50, 72, 22).dot(28, 28, 11).dot(84, 28, 8); icons["smoke"] = i
i = Icon(); i.arc(26, 50, 22, 0, 360, 11).line((46, 50), (94, 50), w=11).line((72, 50), (72, 70), w=10).line((89, 50), (89, 76), w=10); icons["key"] = i
i = deer(Icon(), 0, 12, .68); i.d = i.d; deer(i, 40, 0, .6); icons["decoy"] = i
i = Icon(); i.dot(34, 58, 26, 30).dot(62, 58, 27, 30).line((49, 34), (56, 10), w=7).dot(72, 18, 15, 7); i.dot(28, 50, 6, 9, on=0); icons["food"] = i
i = Icon(); i.arc(50, 52, 36, -50, 230, 11).poly((82, 6), (90, 40), (58, 30)).line((50, 32), (50, 54), w=9).line((50, 54), (66, 62), w=9); icons["reload"] = i
i = Icon()
for s in (-1, 1):
    X = lambda v: 50 + s * v
    i.poly((X(10), 30), (X(22), 2), (X(28), 34)).poly((X(26), 40), (X(48), 26), (X(44), 56), (X(28), 58))
i.dot(50, 44, 28, 24).poly((28, 50), (72, 50), (66, 86), (34, 86)).dot(50, 84, 18, 12)
for s in (-1, 1): i.poly((50 + s * 7, 46), (50 + s * 20, 36), (50 + s * 18, 50), on=0).dot(50 + s * 8, 80, 3.4, 4.4, on=0)
icons["dragon"] = i
i = Icon(); i.dot(50, 74, 46, 13).poly((24, 72), (40, 30), (62, 4), (84, 14), (68, 22), (76, 72)); i.line((27, 62), (74, 62), w=6, on=0); i.dot(52, 42, 6, on=0); icons["wizard"] = i
i = Icon(); i.arc(50, 50, 40, 20, 160, 8).arc(50, 50, 40, 200, 340, 8).arc(50, 50, 24, 110, 250, 7).arc(50, 50, 24, 290, 430, 7).dot(50, 50, 9); icons["blink"] = i
i = Icon(); i.poly(*[(62 + math.sin(k * math.pi / 4) * (34 if k % 2 == 0 else 12), 38 - math.cos(k * math.pi / 4) * (34 if k % 2 == 0 else 12)) for k in range(8)]); i.line((40, 58), (8, 90), w=8).line((56, 70), (38, 90), w=5).line((30, 46), (12, 64), w=5); icons["spell"] = i
i = Icon()
for k in range(6):   # a snowflake
    a = k * math.pi / 3; c, s = math.cos(a), math.sin(a); at = lambda r, o=0: (50 + c * r - s * o, 50 + s * r + c * o)
    i.line((50, 50), at(45), w=8).line(at(26), at(40, 13), w=6).line(at(26), at(40, -13), w=6)
icons["freeze"] = i
i = Icon(); i.poly(*[(50 + x, y) for x, y in ((0, 4), (13, 22), (26, 36), (33, 56), (28, 78), (12, 94), (-12, 94), (-28, 78), (-33, 58), (-24, 38), (-14, 50), (-10, 26))]).poly(*[(50 + x, y) for x, y in ((2, 50), (13, 66), (12, 82), (0, 90), (-12, 82), (-12, 68))], on=0); icons["flame"] = i
i = Icon(); i.dot(50, 48, 31, 30).dot(24, 24, 9).dot(76, 24, 9).dot(33, 60, 17, 14).dot(67, 60, 17, 14)   # a groundhog
i.dot(38, 38, 4.6, on=0).dot(62, 38, 4.6, on=0).dot(50, 52, 8, 5, on=0); i.poly((42, 66), (58, 66), (57, 90), (43, 90)).line((50, 70), (50, 90), w=2.6, on=0).line((38, 66), (62, 66), w=3, on=0); icons["groundhog"] = i
i = Icon(); i.poly(*[(50 + 46 * math.cos(a), 74 - (34 if k % 2 else 25) * math.sin(a)) for k in range(13) for a in [math.pi * k / 12]]).line((4, 82), (96, 82), w=9); i.dot(50, 74, 21, 15, on=0)
for a, b in ((-26, 12), (0, 2), (26, 12)): i.line((50 + a, 36), (50 + a * 1.35, b + 8), w=8)
icons["dig"] = i
# The beasts
i = Icon(); i.dot(50, 54, 38, 36).dot(20, 24, 13).dot(80, 24, 13)
i.dot(20, 24, 6, on=0).dot(80, 24, 6, on=0)
for s in (-1, 1): i.poly((50 + s * 8, 48), (50 + s * 27, 38), (50 + s * 24, 52), on=0)
i.dot(50, 62, 10, 7, on=0).line((50, 66), (50, 76), w=4, on=0).line((36, 78), (64, 78), w=5, on=0).poly((38, 78), (46, 78), (42, 88), on=0).poly((54, 78), (62, 78), (58, 88), on=0); icons["bear"] = i
i = Icon()
for k in range(14):
    a = k * math.pi / 7; i.poly((50 + 30 * math.cos(a - .24), 50 + 30 * math.sin(a - .24)), (50 + 49 * math.cos(a), 50 + 49 * math.sin(a)), (50 + 30 * math.cos(a + .24), 50 + 30 * math.sin(a + .24)))
i.dot(50, 50, 38)
i.arc(50, 50, 31, 0, 360, 3); i.d.ellipse(i.s([(20, 20), (80, 80)]), outline=0, width=int(3.4 * N / 100))
for s in (-1, 1): i.poly((50 + s * 6, 45), (50 + s * 20, 36), (50 + s * 18, 48), on=0)
i.poly((41, 54), (59, 54), (50, 63), on=0).line((50, 62), (50, 69), w=3.4, on=0).line((40, 72), (50, 68), (60, 72), w=3.6, on=0); icons["lion"] = i
i = Icon()
for s in (-1, 1): i.poly((50 + s * 22, 30), (50 + s * 46, 20), (50 + s * 42, 0), (50 + s * 32, 14), (50 + s * 14, 18))
i.dot(50, 50, 34, 38)
for k in range(7): x = 20 + k * 10; i.poly((x - 7, 74), (x + 7, 74), (x, 98 - abs(k - 3) * 4))
i.dot(50, 54, 25, 24, on=0).dot(50, 54, 21, 20)
for s in (-1, 1): i.poly((50 + s * 4, 50), (50 + s * 16, 42), (50 + s * 14, 54), on=0).poly((50 + s * 9, 66), (50 + s * 15, 66), (50 + s * 12, 56), on=0)
i.line((36, 67), (64, 67), w=4, on=0); icons["yeti"] = i
i = Icon(); i.poly((2, 40), (30, 34), (44, 20), (60, 20), (70, 34), (98, 40), (98, 56), (60, 60), (2, 54)).poly((8, 64), (62, 70), (98, 66), (92, 82), (60, 90), (14, 78))
i.dot(53, 32, 6, on=0)
for k in range(7): x = 10 + k * 9; i.poly((x, 52), (x + 8, 52), (x + 4, 64)).poly((x + 4, 72), (x + 12, 72), (x + 8, 61))
i.dot(9, 42, 3, on=0); icons["gator"] = i
i = Icon(); i.dot(50, 26, 20, 24).dot(50, 48, 36, 34).dot(50, 72, 30, 22)
for s in (-1, 1): i.dot(50 + s * 38, 50, 9, 12).dot(50 + s * 13, 50, 5, on=0).dot(50 + s * 6, 66, 3.6, on=0)
i.line((26, 41), (74, 41), w=6, on=0).line((32, 80), (68, 80), w=4.6, on=0); icons["gorilla"] = i
i = Icon()
for s in (-1, 1): i.poly((50 + s * 6, 46), (50 + s * 26, 14), (50 + s * 49, 4), (50 + s * 46, 24), (50 + s * 47, 40), (50 + s * 38, 50), (50 + s * 36, 62), (50 + s * 8, 66))
i.dot(50, 50, 13, 22).dot(50, 24, 9, 10).poly((44, 16), (40, 0), (50, 10), (56, 0), (57, 16)).poly((54, 20), (68, 26), (54, 30)).poly((40, 62), (60, 62), (68, 98), (55, 84), (50, 100), (45, 84), (32, 98)); i.dot(51, 23, 2.4, on=0); icons["phoenix"] = i
i = Icon(); i.dot(24, 26, 11).dot(76, 26, 11).dot(50, 46, 37, 32).poly((22, 58), (78, 58), (60, 94), (40, 94)).dot(50, 90, 11, 9)
for s in (-1, 1): i.poly((50 + s * 12, 16), (50 + s * 28, 20), (50 + s * 25, 58), (50 + s * 11, 80), (50 + s * 8, 74), on=0).dot(50 + s * 18, 48, 4)
i.dot(50, 88, 5, 3.6, on=0); icons["badger"] = i
i = Icon()
for k in range(3): x = 26 + k * 24; i.poly((x + 12, 4 + abs(k - 1) * 8), (x + 9, 40), (x - 4, 76), (x - 18, 98 - abs(k - 1) * 8), (x - 9, 60), (x - 1, 30))
icons["claw"] = i
ORDER = ["deer", "hunter", "clock", "dart", "net", "bush", "bounce", "taunt", "lock", "tree", "star", "bolt", "paw", "eye", "aim", "friends",
         "kangaroo", "goat", "otter", "monkey", "kick", "ram", "fish", "poop", "map", "shuffle", "swing", "drop",
         "coin", "whistle", "drone", "smoke", "key", "decoy", "food", "reload",
         "dragon", "wizard", "blink", "spell", "freeze", "flame", "groundhog", "dig",
         "bear", "lion", "yeti", "gator", "gorilla", "phoenix", "badger", "claw"]
sheet = Image.new("RGBA", (1024, 256 * math.ceil(len(ORDER) / 4)))   # IconRows in LowPoly.h is the number of rows
for n, name in enumerate(ORDER):
    shape = grow(icons[name].m.resize((400, 400), Image.Resampling.LANCZOS), 5)
    big = Image.new("L", (512, 512), 0); big.paste(shape, (56, 56))
    im = layer(grow(big, 24), INK); im.alpha_composite(layer(big, (255, 255, 255)))
    sheet.paste(im.resize((256, 256), Image.Resampling.LANCZOS), (n % 4 * 256, n // 4 * 256))
save(sheet, "T_Icons")

# ---- A cartoon splat, for a hunter who was hit in the face
big = Image.new("L", (1024, 1024), 0); d = ImageDraw.Draw(big)
d.ellipse((250, 250, 774, 774), fill=255)
for k in range(17):
    a = k / 17 * 2 * math.pi + rnd.uniform(-.12, .12); far = rnd.uniform(270, 420); fat = rnd.uniform(26, 62)
    x, y = 512 + math.cos(a) * far, 512 + math.sin(a) * far
    d.line([(512, 512), (x, y)], fill=255, width=int(fat * 1.1)); d.ellipse((x - fat, y - fat, x + fat, y + fat), fill=255)
    if k % 3 == 0:
        x, y, r = 512 + math.cos(a + .1) * 465, 512 + math.sin(a + .1) * 465, rnd.uniform(14, 28); d.ellipse((x - r, y - r, x + r, y + r), fill=255)
big = Image.fromarray(((gaussian_filter(np.asarray(big).astype(float), 13) > 120) * 255).astype(np.uint8))
im = layer(grow(big, 9), (52, 28, 14)); im.alpha_composite(layer(grow(big, -9), (112, 68, 36)))
inner = np.asarray(grow(big, -34)).astype(float); shine = inner * (1 - np.roll(np.asarray(grow(big, -40)).astype(float) / 255, 20, (0, 1)))
im.alpha_composite(layer(Image.fromarray((gaussian_filter(shine, 3) * .75).astype(np.uint8)), (176, 118, 70)))
for x, y, r in ((400, 420, 34), (585, 610, 26), (610, 400, 18)): ImageDraw.Draw(im).ellipse((x - r, y - r, x + r, y + r), fill=(92, 54, 28, 255))
save(im, "T_Splat", (512, 512))

# ---- Rifle scope: black outside a round window, thin cross with range marks
w = 2048
y, x = np.mgrid[0:w, 0:w]
r = np.hypot(x - w / 2 + .5, y - w / 2 + .5)
R = w * .47
alpha = np.clip((r - R) / 3, 0, 1)
alpha = np.maximum(alpha, np.clip((r - R * .8) / (R * .2), 0, 1) ** 2.2 * .75)
im = layer(Image.fromarray((alpha * 255).astype(np.uint8)), (8, 5, 4))
d = ImageDraw.Draw(im)
for a in range(4):
    dx, dy = [(1, 0), (0, 1), (-1, 0), (0, -1)][a]
    P = lambda t: (w / 2 + dx * t, w / 2 + dy * t)
    d.line([P(R), P(R * .3)], fill=(8, 5, 4, 255), width=14)
    d.line([P(R * .3), P(16)], fill=(8, 5, 4, 255), width=4)
    for t in (.1, .2):
        px, py = P(R * t)
        d.line([(px - dy * 12, py - dx * 12), (px + dy * 12, py + dx * 12)], fill=(8, 5, 4, 255), width=4)
d.ellipse((w / 2 - 5, w / 2 - 5, w / 2 + 5, w / 2 + 5), fill=(255, 80, 30, 255))
save(im, "T_Scope")


# ---- Title: fat rounded letters that bounce, with antlers and leaves
def letters(text, size, spread=0.0):
    """Each letter is drawn on its own, turned a little, and rounded off."""
    font = ImageFont.truetype(FONT, size)
    H = int(size * 1.7)
    line = Image.new("L", (int(font.getlength(text) + size * .16 * len(text) + size), H), 0)
    x = size * .5
    for n, ch in enumerate(text):
        one = Image.new("L", (size * 2, H), 0)
        ImageDraw.Draw(one).text((size, H * .5), ch, font=font, fill=255, anchor="mm")
        one = one.rotate(rnd.uniform(-5, 5) if spread else 0, Image.Resampling.BICUBIC, center=(size, H * .5))
        wide = font.getlength(ch)
        offset = math.sin(n * 1.9) * spread * size
        line.paste(255, (int(x + wide / 2 - size), int(offset)), one)
        x += wide + size * .045
    line = line.crop((0, 0, int(x + size * .5), H))
    soft = gaussian_filter(np.asarray(line).astype(float), size * .035)
    return grow(Image.fromarray(((soft > 118) * 255).astype(np.uint8)), size * .022)


def fancy(mask, top, bottom, size):
    w, h = mask.size
    im = layer(grow(mask, size * .115), INK)
    lower = Image.new("RGBA", mask.size); lower.paste(layer(grow(mask, size * .115), INK), (0, int(size * .05)))
    lower.alpha_composite(im)
    im = lower
    im.alpha_composite(layer(grow(mask, size * .045), (255, 250, 232)))
    a = np.asarray(mask) > 127
    rows = np.where(a.any(1))[0]
    t = np.clip((np.arange(h) - rows[0]) / max(1, rows[-1] - rows[0]), 0, 1)[:, None, None]
    grad = np.broadcast_to(np.array(top) * (1 - t) + np.array(bottom) * t, (h, w, 3)).astype(np.uint8)
    face = Image.fromarray(grad).convert("RGBA"); face.putalpha(mask)
    im.alpha_composite(face)
    shine = np.asarray(grow(mask, -size * .03)).astype(float) * (np.roll(255 - np.asarray(mask).astype(float), int(size * .07), 0) / 255)
    im.alpha_composite(layer(Image.fromarray((gaussian_filter(shine, 2) * .45).astype(np.uint8)), (255, 255, 255)))
    return im


def leaf_picture(size, colour, angle):
    im = Image.new("RGBA", (size * 2, size * 2)); d = ImageDraw.Draw(im)
    half = [(0, 0), (.04, .1), (-.02, .3), (.17, .27), (.2, .5), (.36, .36), (.5, .52), (.56, .27), (.76, .24), (.76, .12), (1, 0)]
    c, s = math.cos(angle), math.sin(angle)
    at = lambda px, py: (size + ((px - .5) * c - py * s) * size * 1.2, size + ((px - .5) * s + py * c) * size * 1.2)
    up, low = [at(*p) for p in half], [at(p[0], -p[1]) for p in half]
    d.polygon(up + low[::-1], fill=colour + (255,)); d.polygon(up, fill=tuple(int(v * .82) for v in colour) + (255,))
    d.line([at(-.25, 0), at(.9, 0)], fill=tuple(int(v * .6) for v in colour) + (255,), width=max(3, size // 16))
    under = layer(grow(im.getchannel("A"), size * .07), INK); under.alpha_composite(im)
    return under


def title():
    one = fancy(letters("WILDLY", 372, .035), (206, 236, 116), (84, 156, 58), 372)
    two = fancy(letters("UNFAIR", 372, .035), (255, 190, 84), (232, 84, 24), 372)
    w = max(one.width, two.width) + 160
    im = Image.new("RGBA", (w, 1080))
    # antlers behind the first line
    a = Icon(); a.m = Image.new("L", (w, 1080), 0); a.d = ImageDraw.Draw(a.m)
    for s in (-1, 1):
        X = lambda v: w / 2 + s * v
        for pts, fat in (([(140, 215), (150, 190), (330, 120), (470, 20)], 40), ([(200, 170), (190, 60), (150, 6)], 32), ([(330, 120), (330, 20)], 30)):
            q = [(X(px), py + 36) for px, py in pts]
            a.d.line(q, fill=255, width=fat, joint="curve")
            for p in q: a.d.ellipse((p[0] - fat / 2, p[1] - fat / 2, p[0] + fat / 2, p[1] + fat / 2), fill=255)
    im.alpha_composite(layer(grow(a.m, 22), INK)); im.alpha_composite(layer(a.m, (226, 190, 140)))
    im.alpha_composite(two.rotate(-3, expand=True, resample=Image.Resampling.BICUBIC), ((w - two.width) // 2, 478))
    im.alpha_composite(one.rotate(2, expand=True, resample=Image.Resampling.BICUBIC), ((w - one.width) // 2, 84))
    for x, y, size, col, ang in ((60, 420, 90, (240, 150, 40), .6), (w - 250, 410, 100, (214, 66, 38), 2.4), (w - 210, 870, 70, (246, 190, 60), 1.2), (40, 860, 80, (214, 66, 38), -.5)):
        im.alpha_composite(leaf_picture(size, col, ang), (int(x), int(y)))
    im = im.crop(im.getbbox())
    wide = Image.new("RGBA", (max(im.width, int(im.height / .5137)), max(im.height, int(im.width * .5137))))   # the shape the menu leaves room for
    wide.alpha_composite(im, ((wide.width - im.width) // 2, (wide.height - im.height) // 2))
    return wide


logo = title()
save(logo, "T_Logo", (1024, int(logo.height * 1024 / logo.width)))
print("logo", 1024, int(logo.height * 1024 / logo.width))

# ---- A picture of each map, photographed in the game: T_Map<name>.png from <folder>/<name>.png
import glob, os
for path in glob.glob(f"{OUT}/maps/*.png"):
    save(Image.open(path).convert("RGBA").resize((1920, 1080), Image.Resampling.LANCZOS), "T_Map" + os.path.splitext(os.path.basename(path))[0])

# ---- Loading picture and the small window shown while Windows starts the game
if len(sys.argv) > 3:
    art = Image.open(sys.argv[3]).convert("RGB")
    save(art.resize((1920, 1080), Image.Resampling.LANCZOS).convert("RGBA"), "T_Loading")
    splash = art.resize((800, 450), Image.Resampling.LANCZOS).filter(ImageFilter.GaussianBlur(2)).convert("RGBA")
    small = logo.resize((430, int(logo.height * 430 / logo.width)), Image.Resampling.LANCZOS)
    splash.alpha_composite(small, (185, (450 - small.height) // 2))
    splash.convert("RGB").save(f"{OUT}/Splash.bmp")

face = Image.new("RGBA", (512, 512)); face.alpha_composite(layer(rounded((512, 512), (10, 10, 502, 502), 110), INK)); face.alpha_composite(layer(rounded((512, 512), (34, 34, 478, 478), 90), ORANGE))
head = grow(icons["deer"].m.resize((400, 400), Image.Resampling.LANCZOS), 4); big = Image.new("L", (512, 512), 0); big.paste(head, (56, 50))
face.alpha_composite(layer(grow(big, 16), INK)); face.alpha_composite(layer(big, CREAM))
face.save(f"{OUT}/Application.ico", sizes=[(16, 16), (32, 32), (48, 48), (64, 64), (128, 128), (256, 256)])
