"""Draws T_Leaves.png, the one picture that every leaf, needle, fern and blade of grass in the game is cut from.

Usage: python make_leaves.py <output folder>
The picture is nearly white, because each plant is tinted in the game. See FLowPoly::Card for the layout.
"""
import math, random, sys
from PIL import Image, ImageDraw
import numpy as np
from scipy.ndimage import uniform_filter

SIZE = 2048
SS = 2                       # drawn at twice the size, then shrunk for smooth edges
rnd = random.Random(11)


def shape(points, x, y, angle, size):
    c, s = math.cos(angle), math.sin(angle)
    return [(x + (px * c - py * s) * size, y + (px * s + py * c) * size) for px, py in points]


# Leaves point along +X from their stalk at 0,0 and are 1 long. Each is one half; the other is its mirror image.
OVAL = [(0, 0), (.12, .12), (.3, .22), (.5, .25), (.7, .19), (.87, .09), (1, 0)]
MAPLE = [(0, 0), (.04, .1), (-.02, .3), (.17, .27), (.2, .5), (.36, .36), (.5, .52), (.56, .27), (.76, .24), (.76, .12), (1, 0)]


def tone(v, warm=0.0):
    v = max(0.0, min(1.0, v))
    return tuple(int(255 * max(0, min(1, k))) for k in (v + warm * .08, v, v - warm * .1)) + (255,)


def leaf(d, half, x, y, angle, size, value, warm=0.0):
    upper = shape(half, x, y, angle, size)
    lower = shape([(px, -py) for px, py in half], x, y, angle, size)
    d.polygon(upper + lower[::-1], fill=tone(value, warm))
    d.polygon(upper, fill=tone(value * .84, warm))          # one half in shade: the cartoon look
    tip = shape([(.9, 0)], x, y, angle, size)[0]
    d.line([(x, y), tip], fill=tone(value * .7, warm), width=max(2, int(size * .022)))


def cell(w, h):
    im = Image.new("RGBA", (w * SS, h * SS), (0, 0, 0, 0))
    return im, ImageDraw.Draw(im), w * SS, h * SS


def cluster(half, count, low, high, spread, twigs):
    im, d, w, h = cell(1024, 1024)
    for i in range(twigs):
        a = i * 2 * math.pi / twigs + rnd.uniform(-.3, .3)
        d.line([(w / 2, h / 2), (w / 2 + math.cos(a) * w * .3, h / 2 + math.sin(a) * h * .3)], fill=tone(.38), width=int(w * .009))
    spots = []
    for i in range(count):
        r = spread * math.sqrt((i + .5) / count)
        a = i * 2.39996 + rnd.uniform(-.35, .35)
        spots.append((r, a))
    for n, (r, a) in enumerate(reversed(spots)):            # outer leaves first, so inner ones lie on top
        size = rnd.uniform(low, high) * w
        x, y = w / 2 + math.cos(a) * r * w, h / 2 + math.sin(a) * r * h
        value = .70 + .30 * n / count + rnd.uniform(-.07, .05)
        leaf(d, half, x, y, a + rnd.uniform(-.7, .7), size, value, rnd.uniform(-1, 1))
    return im


def pine():
    """A bough seen from above: the stalk runs from the bottom (at the trunk) to the tip at the top."""
    im, d, w, h = cell(1024, 1024)
    d.line([(w / 2, h * .99), (w / 2, h * .06)], fill=tone(.42), width=int(w * .02))
    def spray(x0, y0, x1, y1, length):
        steps = max(4, int(math.hypot(x1 - x0, y1 - y0) / (w * .013)))
        direction = math.atan2(y1 - y0, x1 - x0)
        for i in range(steps):
            t = i / steps
            x, y = x0 + (x1 - x0) * t, y0 + (y1 - y0) * t
            for side in (-1, 1):
                a = direction + side * rnd.uniform(.5, .8)
                n = length * (1 - .45 * t) * rnd.uniform(.8, 1.1)
                tip = (x + math.cos(a) * n, y + math.sin(a) * n)
                across = (math.cos(a + math.pi / 2) * w * .0085, math.sin(a + math.pi / 2) * w * .0085)
                d.polygon([(x - across[0], y - across[1]), tip, (x + across[0], y + across[1])], fill=tone(rnd.uniform(.66, 1), rnd.uniform(-.6, .6)))
    for i in range(9):
        t = i / 9
        y = h * (.93 - t * .78)
        reach = w * (.40 * (1 - t) + .07) * (1 if i else .8)
        for side in (-1, 1):
            spray(w / 2, y, w / 2 + side * reach, y - reach * .62, w * .062)
    spray(w / 2, h * .95, w / 2, h * .08, w * .065)
    return im


def blade(d, x, y, lean, height, width, value, warm):
    left, right = [], []
    for i in range(9):
        t = i / 8
        cx = x + lean * t * t
        cy = y - height * (t - .12 * abs(lean) / max(height, 1) * t * t)
        half = width * (1 - t) ** .75 * .5 * (.35 + .65 * min(1, t / .16))      # thin where it leaves the ground
        left.append((cx - half, cy)); right.append((cx + half, cy))
    d.polygon(left + right[::-1], fill=tone(value, warm))
    d.polygon(left + [((a[0] + b[0]) / 2, a[1]) for a, b in zip(left, right)][::-1], fill=tone(value * .86, warm))


def grass():
    im, d, w, h = cell(512, 512)
    for i in range(42):
        t = i / 41
        x = rnd.uniform(.2, .8)
        blade(d, w * (.5 + (x - .5) * .9), h * (1 - .11 * (abs(x - .5) / .3) ** 1.6 - .035 * (i * 7 % 5) / 4), w * (rnd.uniform(-.2, .2) * .6 + (x - .5) * .4), h * rnd.uniform(.4, .93), w * rnd.uniform(.03, .055), .62 + .38 * t, rnd.uniform(-1, 1))
    return im


def fern():
    im, d, w, h = cell(512, 512)
    for lean in (-.36, .34, -.2, .2, 0):
        points = [(w * (.5 + lean * t * (1.1 - .1 * t)), h * (1 - (.9 - abs(lean) * .75) * t + abs(lean) * .35 * t * t)) for t in [i / 22 for i in range(23)]]
        d.line(points, fill=tone(.5), width=int(w * .01))
        for i in range(2, 22):
            (x, y), (x2, y2) = points[i], points[i - 1]
            along = math.atan2(y - y2, x - x2)
            n = w * .125 * math.sin(math.pi * (.16 + .84 * (1 - i / 22)))
            for side in (-1, 1):
                leaf(d, OVAL, x, y, along + side * 1.1, n, rnd.uniform(.78, 1), rnd.uniform(-.7, .7))
    return im


def litter():
    im, d, w, h = cell(512, 512)
    for i in range(30):
        r, a = .4 * math.sqrt((i + .5) / 30), i * 2.39996
        leaf(d, MAPLE if i % 3 else OVAL, w / 2 + math.cos(a) * r * w, h / 2 + math.sin(a) * r * h, rnd.uniform(0, 6.3), w * rnd.uniform(.08, .13), rnd.uniform(.66, 1), rnd.uniform(-1.6, 1.6))
    return im


def reeds():
    im, d, w, h = cell(512, 512)
    for i in range(16):
        x, lean, tall = w * rnd.uniform(.25, .75), w * rnd.uniform(-.12, .12), h * rnd.uniform(.6, .95)
        foot = h * (1 - .1 * (abs(x / w - .5) / .25) ** 1.6 - .03 * (i * 7 % 5) / 4)
        blade(d, x, foot, lean, tall - (h - foot), w * .035, rnd.uniform(.7, 1), 0)
        if i % 3 == 0:
            top = (x + lean * .8, h - tall * .9)
            d.rounded_rectangle([top[0] - w * .018, top[1], top[0] + w * .018, top[1] + h * .17], w * .018, fill=(118, 78, 48, 255))
    return im


def finish(im):
    """Shrinks a cell, clears its border, and spreads leaf colour into the empty parts so edges never look dark."""
    im = im.resize((im.width // SS, im.height // SS), Image.Resampling.LANCZOS)
    a = np.asarray(im).astype(float)
    alpha = a[..., 3:] / 255
    if im.height >= 1024:
        edge = 10; alpha[:edge] = 0; alpha[-edge:] = 0; alpha[:, :edge] = 0; alpha[:, -edge:] = 0
    else:
        edge = 6; alpha[:edge] = 0; alpha[:, :edge] = 0; alpha[:, -edge:] = 0
    total, weight = a[..., :3] * alpha, alpha.copy()
    mean = total.sum((0, 1)) / weight.sum()
    colour, seen = total.copy(), weight.copy()
    for radius in (2, 6, 16):
        blur = lambda x: uniform_filter(x, (radius * 2 + 1, radius * 2 + 1, 1))
        c, s = blur(total), blur(weight)
        fill = np.where(s > .003, c / np.maximum(s, .003), mean)
        colour = np.where(seen > .02, colour, fill)
        seen = np.where(seen > .02, seen, np.where(s > .003, .03, 0))
    solid = np.where(alpha > .02, total / np.maximum(alpha, .02), np.where(seen > .02, colour, mean))
    return Image.fromarray(np.concatenate([solid, alpha * 255], -1).clip(0, 255).astype(np.uint8), "RGBA")


sheet = Image.new("RGBA", (SIZE, SIZE), (0, 0, 0, 0))
for (x, y), picture in {
    (0, 0): cluster(MAPLE, 46, .15, .21, .33, 7),
    (1024, 0): cluster(OVAL, 74, .11, .165, .36, 9),
    (0, 1024): pine(),
    (1024, 1024): grass(),
    (1536, 1024): fern(),
    (1024, 1536): litter(),
    (1536, 1536): reeds(),
}.items():
    sheet.paste(finish(picture), (x, y))
sheet.save(sys.argv[1] + "/T_Leaves.png")
a = np.asarray(sheet)[..., 3] > 100
print("filled: maple %.2f bush %.2f pine %.2f grass %.2f" % (a[:1024, :1024].mean(), a[:1024, 1024:].mean(), a[1024:, :1024].mean(), a[1024:1536, 1024:1536].mean()))
