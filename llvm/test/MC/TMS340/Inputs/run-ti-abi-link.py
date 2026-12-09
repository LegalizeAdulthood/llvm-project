# Assemble, link, and optionally execute the TI ABI probe.
import os
from pathlib import Path
import shutil
import struct
import subprocess
import sys
import tempfile

from ti_dosbox import run_dosbox, run_gspsim
from ti_mame import run_mame_image


def link_probe(mc, inputs, cpu, work, tools, dosbox):
    for name in ("caller", "callee"):
        subprocess.run(
            [mc, "-triple=tms340", f"-mcpu=tms340{cpu}", "-filetype=obj",
             str(inputs / f"{name}.s"), "-o", str(work / f"{name}.obj")],
            check=True,
        )
    shutil.copyfile(inputs / "layout.cmd", work / "layout.cmd")
    shutil.copyfile(tools / "gsplnk.exe", work / "gsplnk.exe")
    (work / "run.bat").write_bytes(
        b"@echo off\r\ngsplnk -e START -o probe.out caller.obj callee.obj layout.cmd > link.log\r\n"
    )
    run_dosbox(dosbox, work)
    outputs = {path.name.lower(): path for path in work.iterdir()}
    if "probe.out" not in outputs:
        raise RuntimeError(outputs["link.log"].read_text(errors="replace"))
    return outputs["probe.out"]


def check_probe(cpu, state):
    # PC at DONE, A7 preserved, A8 from the leaf, both stacks and FP
    # restored, and decimal results 262 and 7 in the two output words.
    expected = (0x11F0, 0x76543210, 7, 0x3700, 0x3800, 0x4000, 0x30, 262, 7)
    if tuple(state) != expected:
        raise RuntimeError(f"TMS340{cpu} ABI state: {tuple(state)} != {expected}")


def check_gspsim(dosbox, work, simulator, image):
    entry = struct.unpack_from("<I", image.read_bytes(), 36)[0]
    commands = [
        f"L {image.name} 0",
        f"PC {entry:X}",
        "RUN 96",
        "SMS 30",
        "SMI 2050 208F 31",
    ]
    files = run_gspsim(dosbox, work, simulator, commands)
    state = files["smsfil.030"].read_text(encoding="ascii").splitlines()
    status, pc, *_ = (int(word, 16) for word in state[0].split())
    regs = [int(word, 16) for word in state[1].split()]
    lo, hi, result, leaf = struct.unpack("<IIII", files["smifil.031"].read_bytes())
    if (lo, hi) != (0x2050, 0x208F):
        raise RuntimeError(f"Unexpected GSPSIM memory range: {lo:X}..{hi:X}")
    check_probe(
        10, (pc, regs[7], regs[8], regs[13], regs[14], regs[15],
             status & 0xFFF, result, leaf),
    )


def check_mame(mame, work, image):
    registers = ("PC", "A7", "A8", "A13", "A14", "SP", "ST")
    state = run_mame_image(mame, work, image, registers, (0x2050, 0x2070))
    check_probe(20, (*state[:6], state[6] & 0xFFF, *state[7:]))


if __name__ == "__main__":
    mc, directory = sys.argv[1:]
    inputs = Path(directory).resolve()
    tools = Path(os.environ["TMS340_TI_TOOLS"]).resolve()
    dosbox = Path(os.environ["TMS340_DOSBOX"]).resolve()
    simulator = os.environ.get("TMS340_GSPSIM")
    mame = os.environ.get("TMS340_MAME")
    for cpu in (10, 20):
        with tempfile.TemporaryDirectory(prefix="ti-abi-", dir=inputs) as scratch:
            work = Path(scratch)
            image = link_probe(mc, inputs, cpu, work, tools, dosbox)
            shutil.copyfile(image, inputs / f"{cpu}.out")
            if cpu == 10 and simulator:
                check_gspsim(dosbox, work, Path(simulator).resolve(), image)
            if cpu == 20 and mame:
                check_mame(Path(mame).resolve(), work, image)
