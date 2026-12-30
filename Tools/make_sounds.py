"""Makes the prototype's sound effects from scratch, so there are no licences to track. Run with any Python 3."""
import math, os, random, struct, sys, wave

RATE = 22050
OUT = sys.argv[1]


def save(name, seconds, fn):
    random.seed(name)
    data = [fn(i / RATE) for i in range(int(seconds * RATE))]
    peak = max(abs(v) for v in data) or 1
    fade = int(.005 * RATE)
    with wave.open(os.path.join(OUT, name + ".wav"), "wb") as w:
        w.setnchannels(1); w.setsampwidth(2); w.setframerate(RATE)
        w.writeframes(b"".join(struct.pack("<h", int(v / peak * 26000 * min(1, (len(data) - i) / fade))) for i, v in enumerate(data)))


def lowpass(amount):
    state = [0.0]
    def step(x):
        state[0] += (x - state[0]) * amount
        return state[0]
    return step


def noise(): return random.uniform(-1, 1)
def tone(f, t): return math.sin(2 * math.pi * f * t)
def note(t, start, f, decay): return tone(f, t - start) * math.exp(-(t - start) * decay) if t >= start else 0


os.makedirs(OUT, exist_ok=True)
# The dart gun: a hard puff of air, a thump behind it, and a hiss that trails off
a, a2 = lowpass(.75), lowpass(.3); save("S_Shot", .6, lambda t: .9 * a(noise()) * math.exp(-t * 42) + .5 * a2(noise()) * math.exp(-t * 11) + 1.1 * math.sin(2 * math.pi * (190 * t - 210 * t * t)) * math.exp(-t * 19) * min(1, t * 400) + .35 * tone(940, t) * math.exp(-t * 75))
save("S_Reload", .3, lambda t: sum(.8 * noise() * math.exp(-(t - s) * 170) + g * tone(f, t) * math.exp(-(t - s) * 60) for s, f, g in ((0, 1250, .5), (.12, 820, .7)) if t >= s))
# Hits: a dart in fur with a rubber squeak, a headshot that rings, a body blow, and out cold with birds
k1 = lowpass(.55); save("S_DartHit", .4, lambda t: k1(noise()) * math.exp(-t * 70) + .8 * math.sin(2 * math.pi * (330 * t - 420 * t * t)) * math.exp(-t * 26) + (.4 * math.sin(2 * math.pi * (900 * (t - .07) + 2600 * (t - .07) ** 2)) * math.exp(-(t - .07) * 17) if t > .07 else 0))
k2 = lowpass(.6); save("S_Headshot", 1.0, lambda t: 1.2 * k2(noise()) * math.exp(-t * 60) + .9 * tone(210 - 200 * min(t, .3), t) * math.exp(-t * 22) + sum(note(t, .03, f, d) * g for f, d, g in ((1568, 5, .5), (2093, 6, .4), (3136, 9, .25), (4186, 13, .12))))
k3 = lowpass(.28); save("S_Thump", .5, lambda t: 1.3 * k3(noise()) * math.exp(-t * 34) + 1.2 * math.sin(2 * math.pi * (125 * t - 105 * t * t)) * math.exp(-t * 11) * min(1, t * 300) + .3 * tone(410, t) * math.exp(-t * 50))
k4 = lowpass(.28)
def knock(t):
    v = 1.3 * k4(noise()) * math.exp(-t * 34) + 1.2 * math.sin(2 * math.pi * (125 * t - 105 * t * t)) * math.exp(-t * 11) if t < .5 else 0
    if .12 < t < .75: u = t - .12; v += .45 * math.sin(2 * math.pi * (1350 * u - 780 * u * u) + .5 * math.sin(2 * math.pi * 7 * u)) * math.sin(math.pi * u / .63) ** .5
    for n in range(5):   # the birds
        u = t - .85 - n * .17
        if 0 < u < .11: v += .3 * math.sin(2 * math.pi * ((2500 + 300 * (n % 2)) * u + 7000 * u * u)) * math.sin(math.pi * u / .11)
    return v
save("S_KnockOut", 1.75, knock)
k5 = lowpass(.5); save("S_DartMiss", .45, lambda t: k5(noise()) * math.exp(-t * 90) + .7 * tone(260, t) * math.exp(-t * 14) * (.55 + .45 * math.sin(2 * math.pi * 31 * t)))
save("S_Marker", .12, lambda t: note(t, 0, 1480, 55) + .7 * note(t, .03, 2217, 50))
b = lowpass(.12); save("S_Step", .16, lambda t: b(noise()) * math.exp(-t * 34))
c = lowpass(.2); save("S_Hoof", .14, lambda t: c(noise()) * math.exp(-t * 45) + .5 * tone(95, t) * math.exp(-t * 40))
d = lowpass(.18); save("S_Leap", .35, lambda t: d(noise()) * math.sin(math.pi * t / .35) ** 2)
save("S_Hit", .4, lambda t: note(t, 0, 520, 14) + note(t, .07, 390, 11) + .3 * noise() * math.exp(-t * 60))
save("S_Cage", .8, lambda t: sum(note(t, s, f, 9) for s in (0, .16) for f in (410, 1130, 1870)) + .5 * noise() * math.exp(-t * 40))
save("S_Free", .8, lambda t: note(t, 0, 523, 6) + note(t, .12, 659, 6) + note(t, .24, 784, 5))
save("S_Tick", .1, lambda t: note(t, 0, 880, 40))
save("S_Horn", 1.5, lambda t: sum(tone(196 * k, t) / k for k in range(1, 7)) * min(1, t * 9) * min(1, (1.5 - t) * 3) * (.85 + .15 * tone(5, t)))
save("S_Bonk", .35, lambda t: tone(240 - 260 * t, t) * math.exp(-t * 13) + .5 * tone(620, t) * math.exp(-t * 30))
save("S_Boing", .7, lambda t: math.sin(2 * math.pi * (180 * t + 260 * t * t) + 5 * math.sin(2 * math.pi * 11 * t)) * math.exp(-t * 5))
save("S_Clang", .9, lambda t: sum(note(t, 0, f, 6) for f in (523, 1307, 2210, 3170)) + .4 * noise() * math.exp(-t * 50))
e = lowpass(.45); save("S_Rustle", .6, lambda t: e(noise()) * (.4 + .6 * abs(math.sin(23 * t))) * math.sin(math.pi * t / .6))
f = lowpass(.3); save("S_Splash", .35, lambda t: f(noise()) * math.exp(-t * 11) * (.6 + .4 * abs(math.sin(40 * t))) + .25 * tone(420 + 900 * t, t) * math.exp(-t * 22))
g = lowpass(.5); save("S_Slap", .45, lambda t: g(noise()) * math.exp(-t * 42) + .5 * tone(300 - 260 * t, t) * math.exp(-t * 24) + (.5 * g(noise()) * math.exp(-(t - .12) * 30) if t > .12 else 0))
h = lowpass(.16); save("S_Splat", .5, lambda t: h(noise()) * math.exp(-t * 9) * (1 + math.sin(2 * math.pi * 17 * t)) + .7 * tone(150 - 90 * t, t) * math.exp(-t * 12))
save("S_Bleat", .75, lambda t: sum(tone(k * (330 - 50 * t), t) / k for k in range(1, 9)) * (.55 + .45 * math.sin(2 * math.pi * 13 * t)) * min(1, t * 14) * min(1, (.75 - t) * 5))
w1, w2 = lowpass(.05), lowpass(.05); save("S_Wind", 6.0, lambda t: w2(w1(noise())) * (.6 + .4 * math.sin(2.1 * t) * math.sin(5.3 * t + 1)) * min(1, t / 1.6) * min(1, (6 - t) / 2))
# The taunts. Each is a rude noise of its own.
def buzz(phase, soft=9): return sum(math.sin(2 * math.pi * phase * k) / k for k in range(1, soft))
def sweep(f0, f1, t, T): return f0 * t + (f1 - f0) * t * t / (2 * T)
m1 = lowpass(.22); save("S_TauntDeer", 1.5, lambda t: m1(buzz(sweep(92, 58, t, 1.5) + .35 * math.sin(2 * math.pi * 9 * t) + .1 * math.sin(2 * math.pi * 23 * t)) * (.55 + .45 * math.sin(2 * math.pi * (17 - 5 * t) * t)) + .25 * noise()) * min(1, t * 30) * min(1, (1.5 - t) * 6))
def fanfare(t):
    tune = ((0, 392), (.17, 392), (.34, 392), (.51, 523), (.95, 466), (1.12, 523))
    start, f = [n for n in tune if n[0] <= t][-1]
    return buzz(f * .5 * (t - start) + .05 * math.sin(2 * math.pi * 7 * t), 12) * min(1, (t - start) * 50) * math.exp(-(t - start) * 1.6)
m2 = lowpass(.5); save("S_TauntRoo", 1.9, lambda t: m2(fanfare(t)) * min(1, (1.9 - t) * 5))
m3 = lowpass(.45); save("S_TauntGoat", 1.7, lambda t: m3(buzz(sweep(430, 640, min(t, .5), .5) + (640 * (t - .5) if t > .5 else 0) + .55 * math.sin(2 * math.pi * 8.5 * t), 14) * (.7 + .3 * math.sin(2 * math.pi * 8.5 * t)) + .5 * noise()) * min(1, t * 12) * min(1, (1.7 - t) * 3))
def giggle(t):
    k = int(t / .13); u = t - k * .13
    return math.sin(2 * math.pi * ((1500 - 70 * k) * u + 2600 * u * u)) * math.sin(math.pi * u / .13) ** .7
save("S_TauntOtter", 1.56, lambda t: giggle(t) + .3 * giggle(t) ** 2)
def hoot(t):
    calls = ((0, .2, 330, 470), (.27, .2, 330, 470), (.54, .2, 340, 500), (.84, .15, 700, 980), (1.02, .15, 700, 1020), (1.2, .15, 720, 1080), (1.38, .24, 760, 1200))
    for start, long, a, b in calls:
        if start <= t < start + long: return buzz(sweep(a, b, t - start, long), 5) * math.sin(math.pi * (t - start) / long) ** .6
    return 0
save("S_TauntMonkey", 1.65, hoot)
# Shops, coins and weather
save("S_Coin", .4, lambda t: note(t, 0, 988, 16) + note(t, .07, 1319, 9))
wh = lowpass(.6); save("S_Whistle", .9, lambda t: (tone(2300 + 90 * math.sin(2 * math.pi * 28 * t), t) + .35 * wh(noise())) * min(1, t * 40) * (.35 if .36 < t < .46 else 1) * min(1, (.9 - t) * 8))
dr = lowpass(.3); save("S_Drone", 2.6, lambda t: dr(buzz(150 * t + .8 * math.sin(2.4 * t), 14)) * (.7 + .3 * tone(23, t)) * min(1, t * 1.5) * min(1, (2.6 - t) * 1.2))
pf = lowpass(.2); save("S_Poof", .8, lambda t: pf(noise()) * min(1, t * 60) * math.exp(-t * 6) + .4 * tone(130 - 80 * t, t) * math.exp(-t * 12))
rn = lowpass(.7); save("S_Rain", 6.0, lambda t: (rn(noise()) * .5 + (noise() if random.random() < .02 else 0)) * min(1, t / 1.5) * min(1, (6 - t) / 2))
# The puppet show while the animals hide: a sneaky plucked tune, and a pot of soup
TUNE = [57, 0, 60, 0, 64, 0, 63, 0, 57, 0, 60, 0, 56, 0, 0, 0, 57, 0, 60, 0, 64, 0, 69, 0, 68, 67, 66, 65, 64, 0, 0, 0]
def pluck(t):
    v = 0
    for k in range(max(0, int(t / .175) - 3), min(len(TUNE), int(t / .175) + 1)):
        if TUNE[k]: v += sum(note(t, k * .175, 440 * 2 ** ((TUNE[k] - 69) / 12) * h, 9 + 5 * h) / h for h in (1, 2, 3))
        if k % 4 == 0: v += .8 * note(t, k * .175, 110 if k % 8 else 82, 12)
    return v
save("S_Tiptoe", 5.6, pluck)
sp = lowpass(.35); save("S_Pot", 1.4, lambda t: sum(math.exp(-(t - s) * 16) * tone(190 + 60 * n + 900 * (t - s), t) for n, s in enumerate((.1, .32, .5, .78, .95, 1.1)) if t > s) + .5 * sp(noise()) * math.exp(-t * 5))

# Dragon ruins: a roar that ends in a squeak, a sleep spell, a teleport and a breath of smoke
dr = lowpass(.3); ds = lowpass(.6)
save("S_TauntDragon", 1.7, lambda t: (dr(buzz(sweep(120, 62, t, 1.1) + .5 * math.sin(2 * math.pi * 19 * t), 12) + .5 * noise()) * min(1, t * 9) * min(1, (1.1 - t) * 9) if t < 1.1 else .5 * tone(1150 + 500 * math.sin((t - 1.1) * 9), t) * min(1, (t - 1.1) * 30) * min(1, (1.6 - t) * 9) if t < 1.6 else 0))
save("S_Spell", .7, lambda t: sum(note(t, k * .035, f, 9) for k, f in enumerate((660, 880, 1175, 1568, 2093))) + .5 * ds(noise()) * math.exp(-t * 14) + .5 * tone(420 - 300 * t, t) * math.exp(-t * 9))
save("S_Blink", .55, lambda t: math.sin(2 * math.pi * (260 * t + 1700 * t * t)) * min(1, t * 30) * math.exp(-t * 5) + note(t, .28, 1760, 12) + note(t, .33, 2637, 12))
br = lowpass(.16); save("S_Breath", 1.1, lambda t: br(noise()) * min(1, t * 6) * min(1, (1.1 - t) * 3) * (1 + .3 * math.sin(2 * math.pi * 27 * t)) + .12 * tone(70, t) * min(1, (1.1 - t) * 3))
# The volcano: being shot out of lava, a sizzle, and lava freezing solid
lv = lowpass(.25); save("S_Lava", 1.5, lambda t: lv(noise()) * math.exp(-t * 3.2) * (1 + .5 * math.sin(2 * math.pi * 21 * t)) + .55 * math.sin(2 * math.pi * (300 * t + 520 * t * t) + 2.5 * math.sin(2 * math.pi * 9 * t)) * min(1, t * 12) * math.exp(-t * 2.4) + .8 * tone(110 - 60 * t, t) * math.exp(-t * 9))
sz = lowpass(.8); save("S_Sizzle", .7, lambda t: (sz(noise()) - .4 * noise()) * min(1, t * 30) * math.exp(-t * 5) + .35 * tone(170 + 240 * t, t) * math.exp(-t * 13))
fz = lowpass(.7); save("S_Freeze", 1.3, lambda t: sum(note(t, k * .055, f, 7) for k, f in enumerate((2637, 2093, 2349, 1760, 1976, 1397, 1568, 1175))) * .5 + (fz(noise()) if random.random() < .25 else 0) * math.exp(-t * 4) + .7 * tone(90, t) * math.exp(-max(0, t - .45) * 14) * (1 if t > .45 else 0))
# The beasts: each has a roar of its own
def roar(f0, f1, T, rough, breath, amount, wobble=13):
    v, w = lowpass(amount), lowpass(amount)
    return lambda t: w(v(buzz(sweep(f0, f1, t, T) + rough * math.sin(2 * math.pi * wobble * t) + rough * .3 * math.sin(2 * math.pi * 31 * t), 16) * (.7 + .3 * math.sin(2 * math.pi * wobble * 2 * t)) + breath * noise())) * min(1, t * 9) * min(1, (T - t) * 2.4)
save("S_RoarBear", 1.7, roar(88, 52, 1.7, .5, 1.1, .3))
save("S_RoarLion", 2.2, lambda t, r=roar(104, 60, 2.2, .7, .9, .34, 9): r(t) * (.75 + .25 * math.sin(2 * math.pi * 3.2 * t)))
save("S_RoarYeti", 1.9, lambda t, r=roar(140, 70, 1.9, .4, 1.6, .36, 17): r(t) + .5 * tone(230 + 120 * math.sin(2.4 * t), t) * min(1, t * 5) * min(1, (1.9 - t) * 2))
save("S_RoarGator", 1.5, lambda t, r=roar(46, 34, 1.5, .25, 1.5, .5, 23): r(t) * (.5 + .5 * abs(math.sin(2 * math.pi * 14 * t))))
gd = lowpass(.2)
def gorilla(t, r=roar(120, 90, .9, .5, .9, .36)):   # a bark, then the chest
    v = r(t) * (abs(math.sin(2 * math.pi * 2.6 * t)) ** .6) if t < .9 else 0
    return v + (sum(math.exp(-(t - s) * 26) * (tone(96, t - s) + .5 * gd(noise())) for s in [.75 + k * .11 for k in range(9)] if t > s) * 1.1)
save("S_RoarGorilla", 1.9, gorilla)
def screech(t): return (buzz(sweep(1150, 620, t, 1.4) + 1.1 * math.sin(2 * math.pi * 11 * t), 7) * (.7 + .3 * math.sin(2 * math.pi * 47 * t)) + .35 * noise()) * min(1, t * 14) * min(1, (1.4 - t) * 2.6)
ph = lowpass(.55); save("S_RoarPhoenix", 1.4, lambda t: ph(screech(t)))
save("S_RoarBadger", 1.3, lambda t, r=roar(170, 110, 1.3, .8, 1.5, .42, 21): r(t))
cs1 = lowpass(.22); save("S_Crash", .8, lambda t: cs1(noise()) * math.exp(-t * 6) * 1.6 + .9 * tone(92 - 50 * t, t) * math.exp(-t * 9))
# The groundhogs' hill
dg = lowpass(.2); save("S_Dig", .5, lambda t: dg(noise()) * (abs(math.sin(2 * math.pi * 4 * t)) ** 3) * (1 + .5 * noise()) * min(1, (.5 - t) * 12))
pu = lowpass(.3); save("S_PopUp", .6, lambda t: tone(140 + 620 * t, t) * math.exp(-t * 9) + .8 * pu(noise()) * math.exp(-t * 14))
cr = lowpass(.06); cs = lowpass(.4); save("S_Crumble", 4.5, lambda t: (2.2 * cr(noise()) * (.6 + .4 * math.sin(9 * t) * math.sin(23 * t)) + (.5 * cs(noise()) if math.sin(31 * t) * math.sin(47 * t) > .55 else 0)) * min(1, t * 5) * min(1, (4.5 - t) / 2))
def cough(t):   # two dry little barks
    a = t if t < .22 else t - .24
    return 0 if a < 0 else (.9 * co(noise()) + .5 * buzz(sweep(330, 190, min(a, .18), .18), 8)) * min(1, a * 90) * math.exp(-a * 17)
co = lowpass(.35); save("S_Cough", .5, cough)
def whistle(t):   # two fingers in the mouth, and then a rude raspberry
    if t < .75: return .6 * math.sin(2 * math.pi * ((1500 * t + 1400 * t * t) if t < .35 else 696 + 2480 * (t - .35) - 1900 * (t - .35) ** 2)) * min(1, t * 30) * min(1, (.75 - t) * 14)
    u = t - .8
    return 0 if u < 0 else buzz(sweep(74, 46, u, .8) + .3 * math.sin(2 * math.pi * 27 * u), 14) * (.5 + .5 * abs(math.sin(2 * math.pi * 21 * u))) * min(1, u * 40) * min(1, (1.6 - t) * 9)
wh = lowpass(.6); save("S_TauntHog", 1.6, lambda t: wh(whistle(t)))
