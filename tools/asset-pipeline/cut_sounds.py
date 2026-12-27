"""Cuts the sounds that were really recorded out of their recordings.

python tools/asset-pipeline/cut_sounds.py <folder with the recordings> <out dir> [name ...]

The recordings are by Joseph Sardin, BigSoundBank.com, all CC0 (https://bigsoundbank.com/licenses.html, read on 2026-12-24).
Get each one from https://bigsoundbank.com/UPLOAD/bwf-en/<number>.wav; its page is https://bigsoundbank.com/search?q=<number>.
Writes S_Real<name>.wav files for import_sounds.py. Everything heard is from the recordings: nothing is made out of numbers here.
"""
import sys
import warnings
from pathlib import Path

import numpy as np
from scipy import signal
from scipy.io import wavfile

from make_sounds import RATE, finish, high_pass, loudness, low_pass, put, seconds

SHOVEL, SHOVEL_ON_STONE, STONES, STEPS, DRILL, WINCH, COIN, WRENCH, SHUTTER, FIRE, CRICKETS, TRACKS, PASSING, BURNER = "1305", "1084", "1022", "0510", "0184", "0708", "0339", "0964", "1498", "1341", "1880", "2149", "2151", "0930"
tapes = {}


def load(folder):
    warnings.filterwarnings("ignore", category=wavfile.WavFileWarning) # the files carry notes that are not sound
    for name in (SHOVEL, SHOVEL_ON_STONE, STONES, STEPS, DRILL, WINCH, COIN, WRENCH, SHUTTER, FIRE, CRICKETS, TRACKS, PASSING, BURNER):
        rate, x = wavfile.read(folder / f"{name}.wav")
        x = x.reshape(len(x), -1).mean(axis=1) / np.iinfo(x.dtype).max
        tapes[name] = signal.resample_poly(x, 160, 147) if rate == 44100 else x


def cut(tape, at, long, out=0.12):
    """A piece from just before its first loud moment after this second, faded out at the end."""
    x = tapes[tape][seconds(at):seconds(at + long + 0.3)]
    level = np.sqrt(signal.fftconvolve(x ** 2, np.ones(240) / 240, "same").clip(0))
    start = max(0, int(np.argmax(level > level.max() * 0.2)) - 240)
    x = x[start:start + seconds(long)].copy()
    assert np.count_nonzero(np.abs(x) > 0.999) < 4, f"{tape} at {at} s is overloaded"
    x[:96] *= np.linspace(0, 1, 96)
    x[-seconds(out):] *= np.cos(np.linspace(0, np.pi / 2, seconds(out))) ** 2
    return x / np.abs(x).max()


def slow(x, times):
    """The same at a lower speed, which makes it bigger and heavier."""
    return signal.resample_poly(x, round(times * 100), 100)


def heavy(x, weight, below=700):
    """Gives a thin recording a body: itself at half speed, only the low part."""
    out = x.copy()
    put(out, 0, weight * low_pass(slow(x, 2), below))
    out[-seconds(0.15):] *= np.linspace(1, 0, seconds(0.15))
    return out


def mix(long, *parts):
    """Lays (second, volume, sound) parts over each other."""
    out = np.zeros(seconds(long))
    for at, gain, x in parts:
        put(out, seconds(at), gain * x)
    out[-seconds(0.15):] *= np.linspace(1, 0, seconds(0.15))
    return out


def endless(tape, at, long, times=1.0, blend=0.6):
    """A loop, this many times slower than the recording: what comes after the end is blended into the start, at the shift where the two fit best."""
    size, over, reach = seconds(long), seconds(blend), seconds(0.05)
    x = slow(tapes[tape][seconds(at):seconds(at + (long + blend + 0.2) / times)], times)[:size + over + reach]
    smooth = signal.windows.hann(seconds(1.2))
    level = np.sqrt(signal.fftconvolve(np.pad(x ** 2, len(smooth), "reflect"), smooth / smooth.sum(), "same")[len(smooth):-len(smooth)])
    x = x / level # an even loudness, so that the loop is not heard coming round
    fits = signal.correlate(x[size:], x[:over], "valid")
    shift = int(np.argmax(fits))
    head, tail = x[:over], x[size + shift:size + shift + over]
    alike = np.clip(np.dot(head, tail) / np.sqrt(np.dot(head, head) * np.dot(tail, tail)), 0, 1)
    t = np.linspace(0, 1, over)
    both = np.sqrt(t ** 2 + (1 - t) ** 2 + 2 * alike * t * (1 - t)) # keeps the loudness through the blend
    out = x[:size + shift].copy()
    out[:over] = (head * t + tail * (1 - t)) / both
    return out


NIGHT = 250  # the second where nothing calls out for a while


def beam():
    """A blowtorch, slowed down to the size of a beam that burns a shaft, over its own roar at a third of the speed."""
    flame, roar = (slow(tapes[BURNER][seconds(9):seconds(9 + 14 / times)], times)[:seconds(13)] for times in (1.5, 3))
    roar = low_pass(roar, 420)
    tapes["beam"] = low_pass(flame, 6000) + roar * 1.1 * flame.std() / roar.std()
    return endless("beam", 0, 10)


def fall():
    """The same flame, twice as big, coming nearer and nearer until it is there after three seconds: far off, only its low part is heard."""
    long, near = 3.6, 3.0
    t = np.arange(seconds(long)) / RATE
    gain = 5 / np.hypot((near - t) / near * 60, 5)  # it passes 5 m away, from 60 m
    out = np.zeros(len(t))
    for times, at, loud in ((1.7, 10, 1), (3.2, 16, 1.6)):
        flame = slow(tapes[BURNER][seconds(at):seconds(at + 6 / times)], times)[:len(t)]
        for low, high, fades in ((40, 300, 0.6), (300, 1200, 1.0), (1200, 5000, 1.6)):
            out += loud * gain ** fades * signal.sosfilt(signal.butter(2, (low, high), "bandpass", fs=RATE, output="sos"), low_pass(flame, 500) if times > 2 else flame)
    return out * np.clip((long - t) / 0.45, 0, 1) ** 1.5 * np.clip(t / 0.3, 0, 1)


def make():
    digs = (16.2, 19.95, 32.35, 35.8, 38.8, 42.2)
    for n, at in enumerate(digs, 1):
        yield f"Dig{n}", heavy(cut(SHOVEL, at, 0.55, 0.25), 0.9)
    for n, at in enumerate((0.1, 3.15, 6.85, 10.3, 23.5), 1):
        yield f"Clank{n}", cut(SHOVEL_ON_STONE, at, 0.6, 0.3)
    for n, at in enumerate((1.05, 2.0, 2.9, 3.85, 6.55, 7.5, 8.4, 9.3), 1):
        yield f"Step{n}", heavy(low_pass(cut(STEPS, at, 0.4, 0.2), 7000), 0.5)
    yield "Land", mix(0.8, (0, 1, heavy(cut(STEPS, 9.3, 0.4, 0.2), 1.2)), (0.03, 0.8, heavy(cut(STEPS, 7.5, 0.4, 0.2), 1.2)), (0.02, 0.5, slow(cut(STONES, 3.0, 0.5), 1.5)))
    falls = [cut(STONES, at, 0.8, 0.3) for at in (6.1, 8.2, 20.0, 21.9, 27.85, 10.0)]
    yield "Pour1", heavy(mix(1.3, (0, 0.8, falls[0]), (0.12, 1, falls[2]), (0.28, 0.8, falls[1]), (0.45, 0.5, falls[3])), 0.6)
    yield "Pour2", heavy(mix(1.3, (0, 0.8, falls[4]), (0.1, 1, falls[3]), (0.25, 0.8, falls[2]), (0.47, 0.5, falls[5])), 0.6)
    yield "Pour3", heavy(mix(1.3, (0, 0.8, falls[1]), (0.14, 1, falls[5]), (0.3, 0.8, falls[4]), (0.42, 0.5, falls[0])), 0.6)
    yield "Dump", heavy(mix(2.4, (0, 0.7, slow(cut(SHOVEL_ON_STONE, 10.3, 0.6, 0.3), 2)), *((0.09 * k, 1 - 0.07 * k, slow(falls[k % 6], 1.25 + 0.1 * (k % 3))) for k in range(11))), 1)
    yield "Coin", cut(COIN, 0, 0.5, 0.2)
    # An impact wrench on compressed air, one squeeze of the trigger each, driving the new part home
    for n, (at, long) in enumerate(((0.15, 0.72), (2.3, 0.62), (4.1, 0.78), (6.2, 0.86)), 1):
        yield f"Wrench{n}", heavy(cut(WRENCH, at, long, 0.2), 0.7, 420)
    # An electric shutter: its motor starts, and then its last second with the stop at the top. The half minute between them is left out
    start, stop = (tapes[SHUTTER][seconds(a):seconds(b)].copy() for a, b in ((0.05, 1.95), (26.9, 28.35)))
    rise = np.sin(np.linspace(0, np.pi / 2, seconds(0.3)))
    start[-len(rise):] *= rise[::-1]
    stop[:len(rise)] *= rise
    yield "Shutter", heavy(mix(3.05, (0, 1, start), (1.6, 1, stop)), 0.5)
    # A small drill in concrete, slowed down to the size of a machine for rock, over its own rumble at a fifth of the speed
    motor, rumble = (slow(tapes[DRILL][seconds(at):seconds(at + 14 / times)], times)[:seconds(13)] for at, times in ((12, 2), (28, 5)))
    rumble = low_pass(rumble, 260)
    tapes["machine"] = low_pass(motor, 3500) + rumble * 0.8 * motor.std() / rumble.std()
    yield "Drill", endless("machine", 0, 5.5)
    yield "Grind", low_pass(high_pass(endless(DRILL, 28, 6.5, 3), 250), 4500)
    yield "Winch", endless(WINCH, 24, 7, 1.4)
    yield "Flare", heavy(cut(FIRE, 0, 3, 1.6), 0.5, 300)  # petrol catching fire
    # A digger on its tracks: driving away, under the same one from beside its tracks
    tapes["mole"] = sum(gain * x / x.std() for gain, x in ((1, tapes[PASSING][seconds(63):seconds(75)]), (0.35, tapes[TRACKS][seconds(34):seconds(46)])))
    yield "Mole", endless("mole", 0, 11)
    yield "OrbitBeam", beam()
    yield "StoneFall", fall()
    yield "Night", low_pass(high_pass(endless(CRICKETS, NIGHT, 24, 1, 2), 180), 5200)  # a meadow in the evening, its crickets moved farther away


def main(folder, out, *only):
    load(Path(folder))
    out = Path(out)
    out.mkdir(parents=True, exist_ok=True)
    for name, x in make():
        if only and name not in only:
            continue
        runs = name in ("Drill", "Grind", "Winch", "Mole", "OrbitBeam", "Night")
        if not runs: # rounds off the tips, which would keep the rest of the sound quiet
            x = np.tanh(1.8 * x / np.abs(x).max())
        x = finish(name, x, runs)
        wavfile.write(out / f"S_Real{name}.wav", RATE, (x * 32767).round().astype(np.int16))
        most, mean = loudness(x)
        assert 20 * np.log10(np.abs(x).max()) - most > 5, f"{name} is squashed"
        print(f"{name:8} {len(x) / RATE:5.2f} s, loudest {most:6.1f}, mean {mean:6.1f}, peak {20 * np.log10(np.abs(x).max()):5.1f} dB")


if __name__ == "__main__":
    main(*sys.argv[1:])
