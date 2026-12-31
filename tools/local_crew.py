"""Run four development game windows on this PC. Add --auto for a short smoke test."""
import argparse
import ctypes
import os
from pathlib import Path
import socket
import subprocess
import time
import uuid


ROOT = Path(__file__).resolve().parents[1]
EDITOR = Path(os.environ.get("UE_ROOT", "C:/Program Files/Epic Games/UE_5.8")) / "Engine/Binaries/Win64/UnrealEditor.exe"
PAINTS = (0, 3, 2, 1)
# Four game processes share one GPU. Keep these overrides out of the game's defaults.
VIDEO = ("t.MaxFPS 24,t.IdleWhenNotForeground 0,sg.ShadowQuality 1,sg.EffectsQuality 1,"
         "sg.GlobalIlluminationQuality 0,sg.ReflectionQuality 0,sg.PostProcessQuality 1,"
         "sg.TextureQuality 1,r.Shadow.Virtual.Enable 0,r.Streaming.PoolSize 384,r.ScreenPercentage 75")


def main():
    parser = argparse.ArgumentParser(description=__doc__)
    parser.add_argument("--auto", action="store_true", help="ready all robots, take screenshots, launch and quit")
    parser.add_argument("--package", type=Path, help="Windows folder of a Development package, instead of Unreal Editor")
    args = parser.parse_args()
    if args.package:
        # Own each game process directly, without the bootstrapper in the Windows folder.
        binary = args.package.resolve() / "Krater/Binaries/Win64/Krater.exe"
        if not binary.is_file():
            parser.error(f"Development game executable missing: {binary}")
        launch = [str(binary)]
    elif not EDITOR.is_file():
        parser.error("Set UE_ROOT to your Unreal Engine installation.")
    else:
        launch = [str(EDITOR), str(ROOT / "Krater.uproject")]
    user = ctypes.windll.user32
    width = min(800, user.GetSystemMetrics(0) // 2 - 16)
    height = min(width * 9 // 16, user.GetSystemMetrics(1) // 2 - 55)
    width = height * 16 // 9
    with socket.socket(socket.AF_INET, socket.SOCK_DGRAM) as sock:
        sock.bind(("127.0.0.1", 0))
        port = sock.getsockname()[1]
    run = ROOT / "Saved/LocalCrew" / time.strftime("%Y%m%d-%H%M%S")
    print(run, flush=True)
    games = []
    try:
        for seat in range(4):
            folder = run / str(seat)
            folder.mkdir(parents=True)
            log = folder / "game.log"
            settings = folder / "GameUserSettings.ini"
            settings.write_text(f"[Krater]\nPlayer={uuid.uuid4().hex.upper()}\n", encoding="ascii")
            address = "/Engine/Maps/Entry?listen" if not seat else f"127.0.0.1:{port}"
            cmd = [*launch, address + f"?Name=Miner{seat+1}",
                   "-game", "-nosteam", "-nop4", "-nosplash", "-nosound", "-unattended",
                   "-KraterDemo", "-KraterCoop", f"-KraterLocalCrew={seat}", "-MULTIHOME=127.0.0.1",
                   f"-GameUserSettingsINI={settings}", f"-abslog={log}", "-FORCELOGFLUSH",
                   "-windowed", f"-ResX={width}", f"-ResY={height}", "-ForceRes",
                   f"-WinX={seat % 2 * (width + 12)}", f"-WinY={seat // 2 * (height + 38)}",
                   "-NoSaveConfig", "-NoVSync", f"-ExecCmds={VIDEO}"]
            if not seat:
                cmd.append(f"-port={port}")
            if args.auto:
                cmd.extend(["-KraterAutoCrew", f"-KraterShots={folder}"])
            games.append(subprocess.Popen(cmd, cwd=binary.parent if args.package else ROOT))
            deadline = time.monotonic() + 180
            while not log.exists() or f"LocalCrew seat={seat} lobby" not in log.read_text(errors="replace"):
                if time.monotonic() > deadline or any(p.poll() is not None for p in games):
                    raise SystemExit(f"Lobby failed. See {log}")
                time.sleep(1)
            print(f"Miner {seat+1} connected", flush=True)
        if not args.auto:
            print("Ready all four players, then launch from the host window.", flush=True)
            for game in games:
                game.wait()
            return
        for seat, game in enumerate(games):
            folder = run / str(seat)
            try:
                result = game.wait(timeout=150)
            except subprocess.TimeoutExpired:
                raise SystemExit(f"Launch timed out. Check LocalCrew lines under {run}") from None
            if result or f"dig paint={PAINTS[seat]} players=4" not in (folder / "game.log").read_text(errors="replace"):
                raise SystemExit(f"Launch failed. See {folder}")
            for view in ("lobby", "dig"):
                if not (folder / f"{view}.png").is_file():
                    raise SystemExit(f"Missing {view} screenshot in {folder}")
        print("PASS: four players entered the dig with their chosen robots.")
    finally:
        for game in games:
            if game.poll() is None:
                game.terminate()


if __name__ == "__main__":
    main()
