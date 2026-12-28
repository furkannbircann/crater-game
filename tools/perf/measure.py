"""Plays a tour of the game a few times and shows what its frames cost, step by step.

    python tools/perf/measure.py tour|crowd|drones|crew|bridge|up|sky|maze|core|moon|star|blast [runs]     plays it, 3 times unless told otherwise
    python tools/perf/measure.py check                 tries the reader on a small made-up profile

The game plays off the screen at 1080p and too quiet to hear. It has to be alone: another game, the editor or a build beside it spoils the numbers.
Frames that do not count, KraterStep 0 (see KraterDemo.h), are left out. The profiles stay in Saved/Profiling/CSV, as krater-<tour>-<run>.csv.
The idle column is what every program together left of the processor, in the engine's own unit. Less of it in one run than in the others: something else was at work.
"""
import csv
import re
import subprocess
import sys
import tempfile
import time
from pathlib import Path
from statistics import median

ROOT = Path(__file__).resolve().parents[2]
TOURS = {'tour': ['-ini:Game:[/Script/Krater.KraterTuning]:StartMoney=60000'], 'crowd': ['-KraterCrowd'], 'drones': ['-KraterCrowd', '-KraterDrones'], 'crew': ['-KraterCrowd', '-KraterCrew'], 'bridge': ['-KraterCrowd', '-KraterSpan'], 'maze': ['-KraterMaze'], 'core': ['-KraterCore'], 'up': ['-KraterCrowd', '-KraterUp'], 'sky': ['-KraterCrowd', '-KraterUp', '-KraterOpen'], 'giant': ['-KraterCrowd', '-KraterUp', '-KraterOpen', '-KraterNear'], 'star': ['-KraterStar', '-KraterHour=22'], 'moon': ['-KraterMoon'], 'blast': ['-KraterBlast', '-KraterHour=22']}
SLOW, HITCH = 16.7, 25  # ms: a frame that misses 60 a second, and one that is felt
PARTS = {'game': 'GameThreadTime', 'render': 'RenderThreadTime', 'rhi': 'RHIThreadTime', 'gpu': 'GPUTime', 'draws': 'RHI/DrawCalls'}


def play(tour, run):
    """Plays the tour once. Returns the profile and what the game wrote."""
    game = re.search(r'^  run: .*?"([^"]+UnrealEditor\.exe)"', (ROOT / 'project.yaml').read_text(encoding='utf-8'), re.M)[1]
    name = f'krater-{tour}-{run}'
    profile = ROOT / 'Saved/Profiling/CSV' / f'{name}.csv'
    profile.unlink(missing_ok=True)  # or a game that crashes would leave the last one to be read
    with tempfile.TemporaryDirectory() as settings:
        done = subprocess.run([game, ROOT / 'Krater.uproject', '-game', '-RenderOffscreen', '-ResX=1920', '-ResY=1080', '-KraterDemo', *TOURS[tour],
            '-ini:Game:[/Script/Krater.KraterTuning]:Volume=0.002', f'-GameUserSettingsINI={settings}/user.ini', '-csvGpuStats', '-dpcvars=r.GPUCsvStatsEnabled=1',
            f'-ExecCmds=r.SetRes 1920x1080w,r.VSync 0,t.MaxFPS 0,r.ProfileGPU.ShowUI 0,csvprofile startfile={name},csvprofile start', '-stdout', '-FullStdOutLogOutput'],
            capture_output=True, timeout=300)
    log = done.stdout.decode('utf-8', 'replace')
    profile.with_suffix('.log').write_text(log, encoding='utf-8')
    if done.returncode or not profile.exists():
        sys.exit(f'{name}: the game ended with {done.returncode}, see {profile.with_suffix(".log")}')
    return profile, log


def read(profile):
    """The frames that count, by step: for each its time, what every part of it took, and when it was."""
    with open(profile, encoding='utf-8', errors='replace', newline='') as file:
        rows = list(csv.reader(file))
    head = max(n for n, row in enumerate(rows) if row and row[0] == 'EVENTS')  # it is written again at the end, with the columns that came later
    if head < len(rows) - 2 or head == 0:
        sys.exit(f'{profile} is not finished')
    place = {name: n for n, name in enumerate(rows[head])}
    steps = {}
    for row in rows[1:head]:
        value = lambda name: float(row[place[name]] or 0) if place[name] < len(row) else 0
        if value('KraterStep'):
            steps.setdefault(int(value('KraterStep')), []).append({'frame': value('FrameTime'), 'idle': value('CPUUsage_Idle'), **{part: value(column) for part, column in PARTS.items()}})
    return steps


def share(values, part):
    """The value that this share of them does not exceed."""
    return sorted(values)[min(len(values) - 1, int(len(values) * part))]


def show(runs, names):
    """One line for each step, and one for all of them. Where the runs differ, one number for each."""
    print(f'{"step":38}{"frames":>7}  {"median ms, each run":22}{"99% within, each run":24}{"worst":>6}  {f"over {SLOW}":>9}{f"over {HITCH}":>9}{"idle":>10}' + ''.join(f'{part:>8}' for part in PARTS))
    steps = sorted(set().union(*runs))
    for step in [*steps, None]:
        parts = [[frame for n, frames in run.items() if step in (n, None) for frame in frames] for run in runs]
        times = [[frame['frame'] for frame in part] for part in parts]
        every = [frame for part in parts for frame in part]
        idle = '/'.join(f'{median(frame["idle"] for frame in part):.0f}' for part in parts)
        over = lambda limit: '/'.join(str(sum(time > limit for time in part)) for part in times)
        print(f'{"all" if step is None else f"{step} {names[step]}"[:37]:38}{len(every):7}  {" ".join(f"{median(part):.1f}" for part in times):22}{" ".join(f"{share(part, 0.99):.1f}" for part in times):24}'
            f'{max(map(max, times)):6.0f}  {over(SLOW):>9}{over(HITCH):>9}{idle:>10}' + ''.join(f'{median(frame[part] for frame in every):8.{0 if part == "draws" else 1}f}' for part in PARTS))


def check():
    columns = ['EVENTS', 'FrameTime', 'CPUUsage_Idle', *PARTS.values()]
    frames = [['', '900', *'911111', '0']] + [['', str(n), *'912345', '2'] for n in range(1, 101)] + [['', '7', *'912345']]  # one that does not count, a hundred that do, one before the step was known
    with tempfile.TemporaryDirectory() as folder:
        profile = Path(folder) / 'made-up.csv'
        profile.write_text('\n'.join(','.join(row) for row in [columns, *frames, [*columns, 'KraterStep'], ['[HasHeaderRowAtEnd]', '1']]))
        steps = read(profile)
    assert list(steps) == [2] and len(steps[2]) == 100 and steps[2][0] == {'frame': 1, 'idle': 9, 'game': 1, 'render': 2, 'rhi': 3, 'gpu': 4, 'draws': 5}
    assert share([frame['frame'] for frame in steps[2]], 0.99) == 100 and share([1, 2, 3], 0.5) == 2
    print('the reader works')


def main():
    if sys.argv[1:] == ['check']:
        return check()
    if len(sys.argv) < 2 or sys.argv[1] not in TOURS:
        sys.exit(__doc__)
    runs, names = [], []
    for run in range(1, int(sys.argv[2]) + 1 if len(sys.argv) > 2 else 4):
        start = time.time()
        profile, log = play(sys.argv[1], run)
        runs.append(read(profile))
        names = re.findall(r'KraterDemo: ([^|\n]+?) \| [\d.]+ s,', log)
        print(f'run {run}: {time.time() - start:.0f} s, {len(names)} steps', flush=True)
        for line in log.splitlines():
            if re.search(r'KraterDemo: [A-Z][A-Z ]{5,}|Fatal error|Ensure condition', line):  # a tour writes what went wrong in capitals
                print('   ', re.sub(r'^(\[[^\]]*\])+', '', line)[:200])
    show(runs, names)


if __name__ == '__main__':
    main()
