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
a = lowpass(.35); save("S_Shot", .5, lambda t: a(noise()) * math.exp(-t * 16) + .6 * tone(170 - 150 * t, t) * math.exp(-t * 20))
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
