# Run a batch file with the given isolated directory as the DOS C: drive.
import os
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
