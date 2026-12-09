# Link the native TI COFF debug fixtures using GSPLNK 5.01.
import os
from pathlib import Path
import shutil
import struct
import subprocess
import sys
import tempfile

from ti_dosbox import run_dosbox


def check_simulator(dosbox, work, simulator, image):
    shutil.copyfile(simulator, work / "gspsim.exe")
    entry, _, data = struct.unpack_from("<III", image.read_bytes(), 36)
    commands = [
        f"L {image.name} 0",
        f"PC {entry:X}",
        "SMS 30",
        "SS",
        "SMS 31",
        "RUN 2",
        "SMS 32",
        f"SMI {data:X} {data + 15:X} 33",
        "Q *",
    ]
    (work / "gspinput.000").write_bytes(
        ("\r\n".join(commands) + "\r\n").encode("ascii")
    )
    (work / "run.bat").write_bytes(
        b"@echo off\r\nset GSPDIR=C:\\\r\ngspsim -f\r\n"
    )
    run_dosbox(dosbox, work)

    files = {path.name.lower(): path for path in work.iterdir()}
    registers = []
    for index in (30, 31, 32):
        state = files[f"smsfil.{index:03}"].read_text().splitlines()
        registers.append((int(state[0].split()[1], 16),
                          int(state[1].split()[0], 16)))
    memory = struct.unpack("<IIH", files["smifil.033"].read_bytes())
    expected = [(entry, 0), (entry + 16, 3), (entry + 80, 3)]
    if registers != expected or memory != (data, data + 15, 3):
        raise RuntimeError(f"Unexpected GSPSIM state: {registers}, {memory}")


def link_fixtures(mc, inputs, cpu, dosbox, tools):
    with tempfile.TemporaryDirectory(prefix="ti-debug-", dir=inputs) as scratch:
        work = Path(scratch)
        commands = ["@echo off"]
        for name, entry in (("pixel", "START"), ("types", "entry")):
            subprocess.run(
                [mc, "-triple=tms340", f"-mcpu=tms340{cpu}", "-filetype=obj",
                 str(inputs / f"{name}.s"), "-o", str(work / f"{name}.obj")],
                check=True,
            )
            commands.append(
                f"gsplnk -e {entry} -o {name}.out {name}.obj layout.cmd > {name}.log"
            )
        shutil.copyfile(inputs / "layout.cmd", work / "layout.cmd")
        shutil.copyfile(tools / "gsplnk.exe", work / "gsplnk.exe")
        (work / "run.bat").write_bytes(("\r\n".join(commands) + "\r\n").encode("ascii"))
        run_dosbox(dosbox, work)

        files = {path.name.lower(): path for path in work.iterdir()}
        for name in ("pixel", "types"):
            image = f"{name}.out"
            if image not in files:
                log = files.get(f"{name}.log")
                output = log.read_text(errors="replace") if log else "No linker log"
                raise RuntimeError(f"GSPLNK did not produce {image}\n{output}")
            shutil.copyfile(files[image], inputs / f"{cpu}.{image}")
        simulator = os.environ.get("TMS340_GSPSIM")
        if cpu == 10 and simulator:
            check_simulator(dosbox, work, Path(simulator).resolve(), files["pixel.out"])


if __name__ == "__main__":
    mc, directory = sys.argv[1:]
    tools = Path(os.environ["TMS340_TI_TOOLS"]).resolve()
    dosbox = Path(os.environ["TMS340_DOSBOX"]).resolve()
    for cpu in (10, 20):
        link_fixtures(mc, Path(directory).resolve(), cpu, dosbox, tools)
