"""Makes sounds for the game out of numbers: no recordings, so no licences. cut_sounds.py has the recorded ones.

python tools/asset-pipeline/make_sounds.py <out dir> [name ...]

Writes S_<name>.wav files for import_sounds.py. The same script always gives the same sounds.
How loud each one plays in the game is set in KraterSpeaker.cpp; here they are all made equally loud.
"""
import sys
import zlib
from pathlib import Path

import numpy as np
from scipy import signal
from scipy.io import wavfile

RATE = 48000
SOUNDS, LOOPS = {}, {}
rng = np.random.default_rng(0)


def sound(count=1):
    """A sound that is played once, in this many versions."""
    def keep(make):
        for n in range(count):
            SOUNDS[make.__name__ + (str(n + 1) if count > 1 else "")] = make
        return make
    return keep


def loop(make):
    """A sound that runs on. Every part of it repeats exactly after its length, so there is no seam."""
    LOOPS[make.__name__] = make
    return make


# ---- Building blocks. n is always a length in samples.

def seconds(t):
    return int(t * RATE)


def bell(f, centre, octaves):
    return np.exp(-0.5 * (np.log2(np.maximum(f, 1) / centre) / octaves) ** 2)


def noise(n, *peaks):
    """Endless noise, one (centre in Hz, width in octaves, gain) for each hump of its spectrum."""
    f = np.fft.rfftfreq(n, 1 / RATE)
    size = sum(gain * bell(f, centre, wide) / np.sqrt(np.maximum(f, 20)) for centre, wide, gain in peaks)
    x = np.fft.irfft(size * np.exp(2j * np.pi * rng.random(len(f))), n)
    return x / np.sqrt(np.mean(x ** 2))


def drift(n, hz, low=0.0, high=1.0):
    """A slow endless wander between two values, that changes about this many times a second."""
    turns = max(1, round(hz * n / RATE))
    t = np.arange(n) / n
    x = sum(np.sin(2 * np.pi * (k * t + rng.random())) / k ** 0.5 for k in range(1, turns + 1))
    x = (x - x.min()) / (x.max() - x.min())
    return low + (high - low) * x


def phase(n, hz, wow=0.0, wow_hz=3.0):
    """The turns of an endless tone, its pitch swaying by a share."""
    t = np.arange(n) / n
    sway = max(1, round(wow_hz * n / RATE))
    turns = round(hz * n / RATE)
    return turns * t + wow * turns / (2 * np.pi * sway) * np.sin(2 * np.pi * sway * t)


def stack(turns, gains):
    """A tone of harmonics."""
    return sum(gain * np.sin(2 * np.pi * (h * turns + rng.random())) for h, gain in enumerate(gains, 1) if gain)


def glide(n, low, octaves, up, laps, voices=6):
    """A tone that seems to rise or fall for ever: each voice fades in at one end and out at the other."""
    t = np.arange(n) / n
    out = np.zeros(n)
    for v in range(voices):
        at = (laps * t + v / voices) % 1
        # Counted from where the voice came in, so that the end of the loop meets its start
        gone = 2 ** (octaves * at) - 1 if up else 2 ** octaves - 2 ** (octaves * (1 - at))
        turns = low * n / RATE / laps * gone / (octaves * np.log(2))
        out += np.sin(2 * np.pi * turns) * np.sin(np.pi * at) ** 2 # silent where it jumps back
    return out


def struck(n, hz, decay, gain):
    """Something solid that was hit: each partial with its own time to die away."""
    t = np.arange(n) / RATE
    return sum(g * np.sin(2 * np.pi * f * t + rng.random() * 6) * np.exp(-t / d) for f, d, g in zip(hz, decay, gain))


def put(out, at, x, endless=False):
    """Adds a sound at a time in samples; what runs over the end comes back at the start, or is cut off."""
    at = int(at)
    if endless:
        np.add.at(out, (at + np.arange(len(x))) % len(out), x)
    elif at < len(out):
        out[at:at + len(x)] += x[:len(out) - at]


def grit(n, density, low, high, wild=1.1, endless=False):
    """Stones and grains knocking together: many tiny knocks, few of them loud. Density is knocks a second, or one number for each moment."""
    out = np.zeros(n)
    each = np.broadcast_to(density, n) / RATE
    for at in np.flatnonzero(rng.random(n) < each):
        hz = low * (high / low) ** rng.random()
        long = rng.uniform(1.2, 3.5) / hz # a knock rings for a few turns only
        t = np.arange(int(long * 5 * RATE) + 8) / RATE
        put(out, at, rng.lognormal(0, wild) * (low / hz) ** 0.3 * np.sin(2 * np.pi * hz * t + rng.random() * 6) * np.exp(-t / long), endless)
    return out


def swell(n, *points):
    """A line through (seconds, value) points."""
    return np.interp(np.arange(n) / RATE, *zip(*points))


def fade(n, attack, decay):
    t = np.arange(n) / RATE
    return np.minimum(1, t / attack) * np.exp(-t / decay)


def room(x, long, wet, bright=3000, endless=False):
    """A little space round a sound."""
    n = seconds(long * 3)
    tail = rng.standard_normal(n) * np.exp(-np.arange(n) / RATE / long)
    tail[:seconds(0.007)] = 0
    tail = signal.sosfilt(signal.butter(2, [120, bright], "band", fs=RATE, output="sos"), tail)
    tail /= np.sqrt(np.sum(tail ** 2))
    if endless:
        size = len(x)
        folded = np.zeros(size)
        put(folded, 0, tail[:size], True)
        return x + wet * np.fft.irfft(np.fft.rfft(x) * np.fft.rfft(folded), size)
    return x + wet * signal.fftconvolve(x, tail)[:len(x)]


def low_pass(x, hz):
    f = np.fft.rfftfreq(len(x), 1 / RATE)
    return np.fft.irfft(np.fft.rfft(x) / (1 + (f / hz) ** 4), len(x))


def high_pass(x, hz):
    f = np.maximum(np.fft.rfftfreq(len(x), 1 / RATE), 1e-3)
    return np.fft.irfft(np.fft.rfft(x) / (1 + (hz / f) ** 4), len(x))


def unit(x):
    return x / np.sqrt(np.mean(x ** 2))


def warm(x, drive=1.0):
    """Rounds the peaks off, as anything loud does."""
    return np.tanh(unit(x) * 0.5 * drive)


# ---- The tools

@sound(4)
def Dig():
    """A blade going into grit, then what falls off it."""
    n = seconds(0.46)
    push = swell(n, (0, 0.2), (0.012, 1), (0.05, 0.55), (0.15, 0.75), (0.21, 0.12), (0.46, 0))
    crunch = grit(n, 5200 * push, 700, 5200, 1.0)
    crumbs = grit(n, swell(n, (0, 0), (0.17, 0), (0.23, 260), (0.46, 30)), 380, 2100, 0.9)
    body = noise(n, (420, 1.1, 1), (1900, 1.0, 0.7)) * push ** 1.6
    thump = np.sin(2 * np.pi * np.cumsum(swell(n, (0, 150), (0.07, 62), (0.46, 55))) / RATE) * fade(n, 0.003, 0.045)
    metal = struck(n, rng.uniform(0.97, 1.03, 4) * [1740, 2910, 4380, 6120], [0.05, 0.04, 0.03, 0.02], [1, 0.7, 0.5, 0.25]) * fade(n, 0.002, 0.08)
    return room(unit(crunch) * 0.55 + body * 0.5 + unit(crumbs) * 0.28 + thump * 1.5 + metal * 0.16, 0.05, 0.12)


@sound(2)
def Clank():
    """The blade on rock it cannot break."""
    n = seconds(0.6)
    ring = struck(n, rng.uniform(0.96, 1.04, 6) * [1130, 1890, 2960, 4310, 5730, 7420], [0.12, 0.16, 0.11, 0.08, 0.05, 0.03], [0.5, 1, 0.8, 0.55, 0.35, 0.2])
    hit = noise(n, (2600, 1.2, 1)) * fade(n, 0.0005, 0.006)
    thud = np.sin(2 * np.pi * 135 * np.arange(n) / RATE) * fade(n, 0.002, 0.03)
    chips = grit(n, swell(n, (0, 900), (0.05, 260), (0.3, 0)), 1200, 5200)
    return room(ring + hit * 0.9 + thud * 1.3 + unit(chips) * 0.12, 0.09, 0.22, 5000)


@loop
def Drill():
    """A heavy hand drill: the motor's growl, its gears, and the hammer behind the bit."""
    n = seconds(3)
    turns = phase(n, 104, 0.006, 3)
    motor = stack(turns, [1, 0.8, 0.62, 0.5, 0.3, 0.34, 0.2, 0.22, 0.12, 0.13, 0.08, 0.09])
    gears = np.sin(2 * np.pi * 13 * turns) * (0.7 + 0.3 * np.sin(2 * np.pi * turns)) + 0.45 * np.sin(2 * np.pi * 27 * turns + 1.2 * np.sin(2 * np.pi * turns))
    air = noise(n, (1500, 0.9, 1), (4200, 0.6, 0.5)) * (0.55 + 0.45 * np.sin(2 * np.pi * turns))
    out = motor + gears * 0.3 + air * 0.4
    for k in range(78): # 26 blows a second
        blow = struck(2600, rng.uniform(0.95, 1.05, 3) * [210, 640, 1750], [0.012, 0.006, 0.004], [1.5, 0.8, 0.5]) * rng.uniform(0.75, 1.1)
        put(out, k * n / 78 + rng.integers(0, 60), blow, True)
    return warm(high_pass(out, 60), 1.5)


@loop
def Grind():
    """Rock breaking up under the bit."""
    n = seconds(4)
    rough = drift(n, 9, 0.35, 1)
    stones = grit(n, 1500 * rough, 260, 3600, 1.15, True)
    rumble = noise(n, (95, 0.8, 1)) * drift(n, 14, 0.3, 1)
    body = noise(n, (620, 1.1, 1), (2400, 0.8, 0.5)) * rough
    return warm(unit(stones) + rumble * 0.8 + body * 0.55, 1.3)


@loop
def Laser():
    """Thin and hot: a tight buzz, and the ground frying in it."""
    n = seconds(4)
    turns = phase(n, 196, 0.003, 5)
    buzz = high_pass(stack(turns, [1 / h ** 0.85 for h in range(1, 25)]) + stack(phase(n, 197.5), [1 / h ** 0.85 for h in range(1, 25)]), 420)
    buzz *= 1 + 0.35 * np.sin(2 * np.pi * phase(n, 49))
    lens = np.sin(2 * np.pi * phase(n, 2352, 0.002, 7)) * 0.22
    fry = grit(n, 700 * drift(n, 12, 0.2, 1), 3200, 9000, 0.7, True)
    hiss = noise(n, (5200, 0.7, 1)) * drift(n, 10, 0.5, 1)
    return low_pass(unit(buzz) + lens + unit(fry) * 0.42 + hiss * 0.2, 8500)


@loop
def Ion():
    """An open arc: mains buzz that never strikes the same way twice, and loud snaps."""
    n = seconds(5)
    out = np.zeros(n)
    beats = 500 # 100 a second, one for each half turn of the mains
    size = rng.lognormal(0, 0.5, beats) * drift(beats, 6 * beats / RATE, 0.4, 1)
    for k in range(beats):
        m = seconds(rng.uniform(0.003, 0.008))
        burst = noise(m, (900, 1.0, 1), (2700, 0.9, 1)) * np.exp(-np.arange(m) / m * 4) * size[k]
        put(out, k * n / beats + rng.integers(0, 40), burst, True)
    hum = stack(phase(n, 100), [0.5, 1, 0.3, 0.6, 0.2, 0.4, 0.1, 0.25])
    for _ in range(34):
        m = seconds(0.12)
        t = np.arange(m) / RATE
        snap = noise(m, (1800, 1.4, 1)) * (np.exp(-t / 0.0015) * 3 + np.exp(-t / 0.018) * 0.6) * rng.lognormal(0.2, 0.45)
        put(out, rng.integers(0, n), snap * 1.7, True)
    coil = np.sin(2 * np.pi * phase(n, 3100, 0.004, 11)) * drift(n, 8, 0, 0.2)
    return warm(room(out + hum * 0.35 + coil, 0.05, 0.2, 6000, True), 1.2)


@loop
def Gravity():
    """Something heavy pulling, three times a second, and a tone that rises for ever."""
    n = seconds(6)
    pull = (np.arange(n) / n * 18) % 1
    heave = pull ** 2.2 * np.minimum(1, (1 - pull) / 0.12) # swells, then lets go
    sub = np.sin(2 * np.pi * phase(n, 46) + 2.2 * heave) + 0.6 * np.sin(2 * np.pi * phase(n, 92) + 1.5 * heave) + 0.25 * np.sin(2 * np.pi * phase(n, 184) + 3 * heave)
    suck = sum(noise(n, (hz, 0.3, 1)) * np.exp(-((pull - at) / 0.22) ** 2) for hz, at in ((260, 0.3), (420, 0.5), (700, 0.68), (1150, 0.84)))
    rise = glide(n, 110, 3, True, 1)
    return warm(sub * (0.45 + 0.75 * heave) + suck * 0.42 * (0.25 + heave) + rise * 0.3, 1.4)


@loop
def Singularity():
    """A hole in the world: a roar that falls for ever, with things drawn into it backwards."""
    n = seconds(8)
    growl = np.sin(2 * np.pi * phase(n, 38)) + np.sin(2 * np.pi * phase(n, 39.25)) + 0.7 * np.sin(2 * np.pi * phase(n, 76.5) + 1.8 * np.sin(2 * np.pi * phase(n, 19)))
    growl = np.tanh(growl * 1.6) + 0.4 * np.tanh(3 * np.sin(2 * np.pi * phase(n, 114.5)) * np.sin(2 * np.pi * phase(n, 9.5)))
    roar = noise(n, (130, 0.9, 1), (520, 0.7, 0.45)) * drift(n, 5, 0.5, 1)
    fall = glide(n, 65, 4, False, 2, 8)
    out = growl * 0.75 + roar * 0.6 + fall * 0.42
    for _ in range(15): # metal and glass, played backwards
        m = seconds(rng.uniform(0.5, 1.0))
        base = rng.uniform(300, 760)
        piece = struck(m, base * np.array([1, 1.51, 2.27, 3.19, 4.4]), [0.24, 0.2, 0.16, 0.12, 0.08], [1, 0.8, 0.6, 0.4, 0.3])[::-1].copy()
        piece[-240:] *= np.linspace(1, 0, 240)
        put(out, rng.integers(0, n), piece * rng.uniform(0.2, 0.42), True)
    return warm(room(out, 0.25, 0.25, 2500, True), 1.7)


# ---- The player

@sound(5)
def Step():
    """A boot on dry ground: the heel, then the sole."""
    n = seconds(0.3)
    roll = rng.uniform(0.065, 0.09)
    press = swell(n, (0, 0.5), (0.008, 1), (0.035, 0.25), (roll, 0.8), (roll + 0.05, 0.2), (0.24, 0), (0.3, 0))
    sand = grit(n, 3600 * press, 650, 4200, 0.8)
    heel = np.sin(2 * np.pi * np.cumsum(swell(n, (0, 118), (0.05, 58), (0.3, 50))) / RATE) * fade(n, 0.003, 0.028)
    return unit(sand) * 0.5 + noise(n, (520, 1.0, 1)) * press ** 2 * 0.3 + heel * 1.3


@sound()
def Land():
    """Both boots at once."""
    n = seconds(0.55)
    boom = np.sin(2 * np.pi * np.cumsum(swell(n, (0, 125), (0.09, 44), (0.55, 38))) / RATE) * fade(n, 0.003, 0.085)
    dust = grit(n, swell(n, (0, 5200), (0.06, 1500), (0.3, 120), (0.55, 0)), 420, 3000, 0.9)
    return room(boom * 1.9 + unit(dust) * 0.42 + noise(n, (260, 1.0, 1)) * fade(n, 0.003, 0.05) * 0.8, 0.07, 0.15)


@loop
def Jet():
    """The jetpack: a hard flame with a flutter in it."""
    n = seconds(5)
    flutter = 0.72 + 0.28 * noise(n, (31, 0.35, 1)).clip(-2, 2) / 2
    flame = noise(n, (170, 0.9, 1), (640, 0.8, 0.55)) * flutter
    jet = noise(n, (3000, 0.9, 1)) * (0.8 + 0.2 * drift(n, 15))
    pipe = stack(phase(n, 88, 0.01, 2), [0.5, 0.3, 0.2, 0.1])
    return warm(flame + jet * 0.3 + pipe * 0.25, 1.4)


# ---- What is found, sold and bought

@sound()
def Crystal():
    """Glass that was waiting to be found."""
    n = seconds(1.7)
    out = np.zeros(n)
    for k, (note, at) in enumerate(((1, 0), (1.5, 0.07), (2, 0.14), (2.5, 0.23))):
        base = 1046.5 * note
        m = seconds(1.4)
        ring = struck(m, base * np.array([1, 1.003, 2.76, 5.4]), [0.38, 0.36, 0.17, 0.07], [0.7, 0.7, 0.32, 0.12]) * np.minimum(1, np.arange(m) / 90)
        put(out, seconds(at), ring * (1, 0.75, 0.6, 0.4)[k])
    out = room(out, 0.22, 0.3, 7000)
    return out * swell(n, (0, 1), (1.4, 1), (1.7, 0))


@sound()
def Coin():
    """The furnace has paid: coins, and a small bell."""
    n = seconds(1.3)
    out = np.zeros(n)
    for at in (0, 0.055, 0.1, 0.17, 0.215, 0.29):
        base = rng.uniform(2900, 3700)
        coin = struck(seconds(0.3), base * np.array([1, 1.42, 2.08]), [0.06, 0.045, 0.03], [1, 0.7, 0.4])
        put(out, seconds(at), coin * rng.uniform(0.3, 0.5))
    for note, at in ((784, 0.02), (1174.7, 0.13), (1568, 0.24)):
        put(out, seconds(at), struck(seconds(0.9), note * np.array([1, 2.0, 3.01]), [0.3, 0.16, 0.08], [1, 0.35, 0.15]) * 0.85)
    return room(out, 0.14, 0.2, 6000) * swell(n, (0, 1), (1.05, 1), (1.3, 0))


@sound()
def Buy():
    """A part that clicks into place, and a rising answer."""
    n = seconds(1.0)
    out = np.zeros(n)
    for at in (0, 0.05, 0.1):
        put(out, seconds(at), struck(seconds(0.08), rng.uniform(0.95, 1.05) * np.array([820, 1900, 3300]), [0.012, 0.01, 0.006], [1, 0.8, 0.5]) * 0.8)
    put(out, seconds(0.17), struck(seconds(0.25), [140, 310, 720, 1500], [0.06, 0.04, 0.03, 0.02], [1.5, 0.8, 0.5, 0.4]))
    for note, at in ((392, 0.18), (523.25, 0.27), (783.99, 0.36)):
        put(out, seconds(at), struck(seconds(0.55), note * np.array([1, 2, 3, 4]), [0.2, 0.12, 0.08, 0.05], [1, 0.45, 0.2, 0.1]) * 0.8)
    return room(out, 0.09, 0.18, 5000) * swell(n, (0, 1), (0.8, 1), (1.0, 0))


@sound()
def No():
    """It cannot be done: two dull low notes."""
    n = seconds(0.34)
    out = np.zeros(n)
    for note, at in ((174, 0), (131, 0.13)):
        m = seconds(0.17)
        t = np.arange(m) / RATE
        tone = sum(np.sin(2 * np.pi * note * h * t) / h ** 1.4 for h in (1, 2, 3, 5))
        put(out, seconds(at), tone * np.minimum(1, t / 0.006) * np.exp(-t / 0.055))
    return out


@sound()
def Click():
    """A switch."""
    n = seconds(0.12)
    out = struck(n, [1350, 2480, 4100], [0.009, 0.007, 0.004], [1, 0.7, 0.4])
    put(out, seconds(0.028), struck(seconds(0.08), [980, 2100], [0.008, 0.005], [0.6, 0.4]))
    return out + noise(n, (3000, 0.8, 1)) * fade(n, 0.0004, 0.002) * 0.4


@sound(2)
def Pour():
    """A load of ground running out of the bag."""
    n = seconds(1.35)
    flow = swell(n, (0, 0), (0.06, 1), (0.8, 0.8), (1.15, 0.2), (1.35, 0)) * (0.7 + 0.3 * drift(n, 9))
    stones = grit(n, 1900 * flow, 320, 2900, 1.0)
    return unit(stones) * 0.8 + noise(n, (480, 1.2, 1), (2200, 0.8, 0.35)) * flow * 0.7


# ---- The machines

@loop
def Winch():
    """The hoist's motor, its gears, and the pawl on the drum."""
    n = seconds(4)
    turns = phase(n, 72, 0.004, 1)
    motor = stack(turns, [1, 0.75, 0.6, 0.35, 0.4, 0.2, 0.22, 0.1])
    gears = np.sin(2 * np.pi * phase(n, 610, 0.006, 2)) * (0.65 + 0.35 * np.sin(2 * np.pi * phase(n, 18)))
    out = motor + gears * 0.24 + noise(n, (1300, 1.0, 1)) * 0.16
    for k in range(36): # nine a second
        tick = struck(seconds(0.09), rng.uniform(0.97, 1.03) * np.array([740, 1620, 2850, 4200]), [0.02, 0.014, 0.01, 0.006], [1, 0.9, 0.6, 0.3])
        put(out, k * n / 36 + rng.integers(0, 120), tick * rng.uniform(1.1, 1.6), True)
    return warm(room(high_pass(out, 45), 0.05, 0.2, 4000, True), 1.3)


@sound()
def Dump():
    """The bucket tips into the steel hopper."""
    n = seconds(1.7)
    drum = struck(n, [88, 143, 226, 318, 507, 790], [0.28, 0.24, 0.2, 0.16, 0.12, 0.08], [1, 0.9, 0.7, 0.5, 0.35, 0.2])
    flow = swell(n, (0, 0.4), (0.05, 1), (0.5, 0.7), (1.2, 0.12), (1.7, 0))
    stones = grit(n, 1700 * flow, 300, 2600, 1.1)
    # The stones make the steel ring as they land
    steel = signal.fftconvolve(stones, struck(seconds(0.4), [231, 402, 655, 1020], [0.09, 0.07, 0.05, 0.035], [1, 0.8, 0.6, 0.4]))[:n]
    return room(drum * 0.9 + unit(stones) * 0.45 + unit(steel) * 0.42, 0.16, 0.25) * swell(n, (0, 1), (1.45, 1), (1.7, 0))


@sound()
def Build():
    """A machine set down and bolted on."""
    n = seconds(1.25)
    out = struck(n, [62, 97, 171, 290, 520, 940], [0.16, 0.14, 0.1, 0.08, 0.05, 0.03], [1.6, 1.2, 0.8, 0.5, 0.4, 0.25])
    out += unit(grit(n, swell(n, (0, 3600), (0.08, 700), (0.3, 0)), 400, 2600)) * 0.35
    for k in range(13): # the wrench
        put(out, seconds(0.42 + k * 0.032), struck(seconds(0.07), rng.uniform(0.97, 1.03) * np.array([530, 1240, 2650]), [0.014, 0.01, 0.007], [0.7, 0.6, 0.4]) * rng.uniform(0.7, 0.95))
    put(out, seconds(0.88), struck(seconds(0.35), [310, 870, 1710, 2900], [0.07, 0.06, 0.045, 0.03], [0.9, 0.8, 0.6, 0.35]))
    return room(out, 0.13, 0.22, 4000) * swell(n, (0, 1), (1.05, 1), (1.25, 0))


@loop
def Fire():
    """The furnace: a deep draught, and wood that cracks in it."""
    n = seconds(9)
    draught = noise(n, (85, 0.9, 1), (330, 0.8, 0.4)) * drift(n, 4, 0.55, 1)
    lick = noise(n, (900, 0.8, 1)) * drift(n, 7, 0.1, 0.5)
    out = draught + lick * 0.4
    for _ in range(95):
        m = seconds(0.05)
        t = np.arange(m) / RATE
        crack = noise(m, (rng.uniform(1100, 3800), 0.7, 1)) * np.exp(-t / rng.uniform(0.0012, 0.006)) * rng.lognormal(-0.1, 0.75)
        put(out, rng.integers(0, n), crack, True)
    return warm(out, 1.1)


# ---- The place, in stereo

def both(make):
    return np.stack([make(), make()], axis=1)


@loop
def Wind():
    """Dry wind over the crater."""
    n = seconds(20)
    gust = drift(n, 0.35, 0.25, 1)

    def side():
        out = noise(n, (170, 1.0, 1)) * (0.4 + 0.6 * gust)
        for hz in (330, 470, 640, 860): # it whistles higher as it blows harder
            out += noise(n, (hz, 0.12, 1)) * np.clip(gust - hz / 1500 + 0.12 * drift(n, 0.8, -1, 1), 0, 1) ** 1.5 * 0.55
        return out + noise(n, (2600, 0.8, 1)) * gust ** 2 * 0.1
    return both(side)


@loop
def Deep():
    """Far under the ground: a hum in the rock, a drop of water, a stone that moves."""
    n = seconds(24)
    hums = [(hz, drift(n, 0.25)) for hz in (49, 73.5, 98, 146.8)]
    falls = [(rng.integers(0, n), rng.uniform(900, 1700), rng.uniform(0.25, 1)) for _ in range(9)]
    shifts = [(rng.integers(0, n), rng.uniform(0.25, 1)) for _ in range(4)]

    def side():
        out = noise(n, (62, 0.7, 1), (210, 0.6, 0.25)) * drift(n, 0.4, 0.55, 1)
        out += sum(np.sin(2 * np.pi * (phase(n, hz, 0.002, 0.2) + rng.random())) * level * 0.5 for hz, level in hums)
        far = np.zeros(n)
        for at, hz, left in falls:
            t = np.arange(seconds(0.09)) / RATE
            put(far, at, np.sin(2 * np.pi * np.cumsum(hz * (1 + 9 * t)) / RATE) * np.exp(-t / 0.016) * np.minimum(1, t / 0.001) * (0.5 + 0.5 * abs(left - rng.random())) * 1.7, True)
        for at, size in shifts:
            put(far, at, grit(seconds(0.7), swell(seconds(0.7), (0, 0), (0.1, 240), (0.7, 0)), 160, 800, 0.8) * size * 0.22, True)
        return out + room(far, 0.75, 1.4, 2600, True)
    return both(side)


# ---- Out

def loudness(x):
    """Loudness as the ear weighs it (ITU BS.1770 filters), in dB, of the loudest tenth of a second."""
    x = x.reshape(len(x), -1)
    shelf = [1.53512485958697, -2.69169618940638, 1.19839281085285], [1, -1.69065929318241, 0.73248077421585]
    high = [1, -2, 1], [1, -1.99004745483398, 0.99007225036621]
    heard = signal.lfilter(*high, signal.lfilter(*shelf, x, axis=0), axis=0)
    power = np.convolve(np.sum(heard ** 2, axis=1), np.ones(4800) / 4800, "same")
    return 10 * np.log10(power.max() + 1e-12), 10 * np.log10(np.mean(power) + 1e-12)


def finish(name, x, endless):
    """Makes a sound as loud as the others and checks it."""
    x = x - x.mean(axis=0)
    if not endless:
        x = high_pass(x, 28)
        x[-480:] *= np.linspace(1, 0, 480)
    most, mean = loudness(x)
    x = x * 10 ** (((-23 - mean) if endless else (-15 - most)) / 20)
    peak = np.abs(x).max()
    if peak > 0.89:
        x = x * 0.89 / peak
    assert np.isfinite(x).all() and np.abs(x.mean(axis=0)).max() < 0.002, f"{name} is broken"
    if endless: # the way over the seam is like any other way
        assert (np.abs(x[0] - x[-1]) < 3 * np.abs(np.diff(x, axis=0)).max(axis=0)).all(), f"{name} has a seam"
    else:
        assert abs(x[-1]) < 1e-3, f"{name} is cut off"
    return x


def main(out, only):
    global rng
    out = Path(out)
    out.mkdir(parents=True, exist_ok=True)
    for name, make in {**SOUNDS, **LOOPS}.items():
        if only and name not in only:
            continue
        rng = np.random.default_rng(zlib.crc32(name.encode()))
        x = finish(name, make(), name in LOOPS)
        wavfile.write(out / f"S_{name}.wav", RATE, (x * 32767).round().astype(np.int16))
        most, mean = loudness(x)
        print(f"{name:12} {len(x) / RATE:5.2f} s, loudest {most:6.1f}, mean {mean:6.1f}, peak {20 * np.log10(np.abs(x).max()):5.1f} dB")


if __name__ == "__main__":
    main(sys.argv[1], sys.argv[2:])
