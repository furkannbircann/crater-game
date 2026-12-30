"""Cuts sounds for the game out of takes that were generated for it.

python tools/asset-pipeline/cut_made.py <folder with the takes> <out dir> [name ...]

The takes were made by OpenAI's Sound plugin in Codex, from prompts written for this game; the chosen ones are in assets/audio/made,
since the same prompt never gives the same sound twice. Strike has a recording of two falling steel bars laid over it (BigSoundBank 1776,
CC0, 1.5 times as slow), for the ring of the steel that the take lacks, and Bore has an electric cement mixer (BigSoundBank 0947, CC0,
without what is above 2600 Hz) laid over it, for the crunching stones. SandStep is the step of the player's robot. Tread
was it before, and sounded like a wooden floor. OrbitAim swells from very quiet, so it is heard from farther down. Refuel was made after a recording of a petrol pump (BigSoundBank 0524, CC0), and DustRise after wind in a chimney (BigSoundBank 0155, CC0).
Ore was made after the three notes that the browser prototype plays for one.
BridgeRun is made out of the rolling of a railway car (BigSoundBank 2727, CC0) with a small motor under it.
A game on Steam has to declare such sounds in its content survey.
Writes S_Made<name>.wav files for import_sounds.py, as loud as the ones of make_sounds.py and cut_sounds.py.
"""
import sys
from pathlib import Path

import numpy as np
from scipy import signal
from scipy.io import wavfile

import cut_sounds
from make_sounds import RATE, finish, loudness, seconds

# How many versions to cut out of a take, how long each may last in seconds, and from how many decibels under the loudest on it is heard, if not 22
ONCE = {
    "Clank": (5, 0.8), "Land": (1, 1.2), "Pour": (3, 2.4), "Crystal": (1, 1.8), "Ore": (1, 0.6, 60), "Coin": (1, 1.4), "Sale": (1, 1.4),
    "Tread": (8, 0.45), "SandStep": (8, 0.45), "No": (1, 0.8), "Click": (1, 0.25), "Press": (1, 0.35), "Pass": (1, 0.1), "Dump": (1, 3.4), "Build": (1, 1.5), "Strike": (1, 2.5), "Depart": (1, 2.0),
    "Reserve": (1, 0.6), "PowerDown": (1, 2.2), "Refuel": (1, 2.0),
    "Scan": (1, 2.2), "LampOn": (1, 0.8), "LampOff": (1, 0.8), "Plug": (1, 0.6), "Switch": (1, 0.4), "LampLow": (1, 1.5),
    "GateOpen": (1, 1.7), "GatePass": (1, 1.0), "DroneDraw": (1, 2.0), "DroneDrop": (1, 2.0),
    "StoneCatch": (1, 1.6), "StoneCrush": (1, 3.2), "OrbitAim": (1, 2.2, 45),
    "GlassStep": (8, 0.35), "MazeTile": (1, 1.2, 40), "MazeSwitch": (1, 1.8, 30), "MazeDoor": (1, 2.4, 40), "MazeSeal": (1, 4.5, 45), "CoreOpen": (1, 4.0, 45), "CoreLift": (1, 1.8, 40), "CoreDown": (1, 1.8, 40),
    "DustRise": (1, 2.6, 45), "SeedFly": (1, 5.4, 45), "MoonKindle": (1, 5.0, 45),
    "BridgeStep": (1, 1.2, 35), "MoonStones": (1, 11.0, 70), "MoonGateFill": (1, 6.0, 60),
    "VeinLight": (1, 4.8, 60), "HeartCrack": (1, 5.0, 60), "HeartLight": (1, 8.0, 70),
    "MoonBurst": (1, 10.5, 70), "BlastWave": (1, 4.8, 60), "MachineBreak": (1, 2.4, 50), "MachineMend": (1, 1.7, 50), "StarBorn": (1, 9.8, 70), "MirrorCatch": (1, 2.0, 60), "SealWake": (1, 4.0, 30), "LidOpen": (1, 14.0, 70), "GiantDig": (1, 3.0, 20), "GiantVoice": (1, 3.0, 40), "GiantTurn": (1, 6.0, 30), "CrystalLand": (1, 5.0, 25), "CrystalTake": (1, 2.0, 80), "SmallLand": (1, 1.4, 50), "SmallFire": (1, 2.6, 60), "SmallVoice": (1, 1.6, 100),
}
LOOPS = ("Drill", "Grind", "Bore", "Laser", "Ion", "Gravity", "Singularity", "Jet", "Winch", "Belt", "FuelPump", "Charger", "Fire", "Deep", "GateLight", "DroneFly", "MazeAir", "MazeHeart", "TinyPick", "BridgeRun", "Quake", "MirrorTurn", "SealClimb")


def events(x, count, long, under=22):
    """The pieces of a take between its silences: the ones that are most like the others in loudness, each up to this long."""
    step = seconds(0.01)
    level = 20 * np.log10(np.sqrt(np.convolve(x ** 2, np.ones(step) / step, "same")) + 1e-6)
    on = level > level.max() - under
    starts, last = [], -RATE
    for at in np.flatnonzero(on):
        if at - last > seconds(0.28):
            starts.append(at)
        last = at
    pieces = []
    for n, at in enumerate(starts):
        begin = max(0, at - seconds(0.012))
        end = min(len(x), begin + seconds(long), starts[n + 1] - seconds(0.06) if n + 1 < len(starts) else len(x))
        piece = x[begin:end].copy()
        out = min(seconds(0.12), len(piece) // 3)
        piece[:96] *= np.linspace(0, 1, 96)
        piece[-out:] *= np.cos(np.linspace(0, np.pi / 2, out)) ** 2
        pieces.append(piece)
    assert len(pieces) >= count, f"only {len(pieces)} of {count}"
    loud = np.array([loudness(p)[0] for p in pieces])
    best = sorted(np.argsort(np.abs(loud - np.median(loud)), kind="stable")[:count])
    return [pieces[n] for n in best]


def make(name, file):
    """Every version of a sound, from one take."""
    rate, x = wavfile.read(file)
    assert rate == RATE, f"{file} has {rate} samples a second"
    x = x.reshape(len(x), -1).mean(axis=1) / np.iinfo(x.dtype).max
    if name in LOOPS:
        cut_sounds.tapes[name] = x
        yield name, finish(name, cut_sounds.endless(name, 0.5, len(x) / RATE - 1.9), True)
        return
    count = ONCE[name][0]
    for n, piece in enumerate(events(x, *ONCE[name]), 1):
        if name != "SandStep":  # sand is all tips: rounded off, it sounds torn
            piece = np.tanh(1.8 * piece / np.abs(piece).max())  # rounds off the tips, which would keep the rest of the sound quiet
        yield name + (str(n) if count > 1 else ""), finish(name, piece, False)


def main(takes, out, only):
    out = Path(out)
    out.mkdir(parents=True, exist_ok=True)
    for file in sorted(Path(takes).glob("*.wav")):
        if only and file.stem not in only:
            continue
        for name, x in make(file.stem, file):
            wavfile.write(out / f"S_Made{name}.wav", RATE, (x * 32767).round().astype(np.int16))
            most, mean = loudness(x)
            print(f"{name:12} {len(x) / RATE:5.2f} s, loudest {most:6.1f}, mean {mean:6.1f}, peak {20 * np.log10(np.abs(x).max()):5.1f} dB")


if __name__ == "__main__":
    main(sys.argv[1], sys.argv[2], sys.argv[3:])
