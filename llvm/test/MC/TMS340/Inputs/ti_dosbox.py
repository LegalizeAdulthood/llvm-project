# Run a batch file with the given isolated directory as the DOS C: drive.
import os
import shutil
import subprocess


def run_dosbox(dosbox, work):
    config = work / "dosbox.conf"
    config.touch()
    subprocess.run(
        [str(dosbox), "-conf", str(config), "-nogui", "-noconsole", "-silent",
         "-fastlaunch", "-c", f'mount c "{work}"', "-c", "c:",
         "-c", "run.bat", "-c", "exit"],
        cwd=dosbox.parent,
        env=dict(os.environ, SDL_AUDIODRIVER="dummy", SDL_VIDEODRIVER="dummy"),
        creationflags=subprocess.CREATE_NO_WINDOW if os.name == "nt" else 0,
        timeout=40,
        check=True,
    )


def run_gspsim(dosbox, work, simulator, commands):
    shutil.copyfile(simulator, work / "gspsim.exe")
    (work / "gspinput.000").write_bytes(
        ("\r\n".join([*commands, "Q *"]) + "\r\n").encode("ascii")
    )
    (work / "run.bat").write_bytes(b"@echo off\r\nset GSPDIR=C:\\\r\ngspsim -f\r\n")
    run_dosbox(dosbox, work)
    return {path.name.lower(): path for path in work.iterdir()}
