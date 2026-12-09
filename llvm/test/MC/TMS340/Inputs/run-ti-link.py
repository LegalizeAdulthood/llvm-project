# Run the TI 5.01 DOS tools in an isolated work directory.
import os
from pathlib import Path
import shutil
import subprocess
import sys
import tempfile


def run_linker(mc, inputs, cpu, dosbox, tools):
    with tempfile.TemporaryDirectory(prefix="ti-link-", dir=inputs) as scratch:
        work = Path(scratch)
        for name in ("start", "routine", "data", "unused", "dupe", "overflow"):
            subprocess.run(
                [mc, "-triple=tms340", f"-mcpu=tms340{cpu}", "-filetype=obj",
                 str(inputs / f"{name}.s"), "-o", str(work / f"{name}.obj")],
                check=True,
            )
        for name in ("layout.cmd", "overflow.cmd"):
            shutil.copyfile(inputs / name, work / name)
        for name in ("gspar.exe", "gsplnk.exe"):
            shutil.copyfile(tools / name, work / name)

        config = work / "dosbox.conf"
        config.touch()
        commands = [
            "@echo off",
            "gspar -r parts.lib routine.obj unused.obj > ar.log",
            "gsplnk -o direct.out -e START start.obj routine.obj data.obj layout.cmd > direct.log",
            "gsplnk -o archiv.out -e START start.obj data.obj -lparts.lib layout.cmd > archiv.log",
            "gsplnk -o dupe.out -e START start.obj routine.obj data.obj dupe.obj layout.cmd > dupe.log",
            "gsplnk -o undef.out -e START start.obj data.obj layout.cmd > undef.log",
            "gsplnk -o over.out overflow.obj overflow.cmd > over.log",
        ]
        (work / "run.bat").write_bytes(("\r\n".join(commands) + "\r\n").encode("ascii"))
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

        files = {path.name.lower(): path for path in work.iterdir()}
        for name in ("dupe.out", "undef.out"):
            if name in files:
                raise RuntimeError(f"GSPLNK unexpectedly produced {name}")
        for name in ("direct", "archiv", "over"):
            image = f"{name}.out"
            log = files.get(f"{name}.log")
            if image not in files:
                output = log.read_text(errors="replace") if log else "No linker log"
                raise RuntimeError(f"GSPLNK did not produce {image}\n{output}")
            shutil.copyfile(files[image], inputs / f"{cpu}.{image}")
        for name in ("ar.log", "dupe.log", "undef.log", "over.log"):
            shutil.copyfile(files[name], inputs / f"{cpu}.{name}")


if __name__ == "__main__":
    mc, directory = sys.argv[1:]
    tools = Path(os.environ["TMS340_TI_TOOLS"]).resolve()
    dosbox = Path(os.environ["TMS340_DOSBOX"]).resolve()
    for cpu in (10, 20):
        run_linker(mc, Path(directory).resolve(), cpu, dosbox, tools)
