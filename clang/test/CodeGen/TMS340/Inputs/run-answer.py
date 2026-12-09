# Execute the compiled function using the TI linker and simulator.
import os
from pathlib import Path
import shutil
import struct
import subprocess
import sys
import tempfile

sys.path.insert(0, str(Path(__file__).resolve().parents[5] / "llvm/test/MC/TMS340/Inputs"))
from ti_dosbox import run_dosbox, run_gspsim


def main(mc, answer):
    inputs = Path(__file__).resolve().parent
    tools = Path(os.environ["TMS340_TI_TOOLS"]).resolve()
    dosbox = Path(os.environ["TMS340_DOSBOX"]).resolve()
    simulator = Path(os.environ["TMS340_GSPSIM"]).resolve()
    with tempfile.TemporaryDirectory(prefix="tms340-answer-", dir=answer.parent) as folder:
        work = Path(folder)
        for src, name in ((inputs / "answer-start.s", "start"), (answer, "answer")):
            subprocess.run(
                [mc, "-triple=tms340", "-mcpu=tms34010", "-filetype=obj",
                 str(src), "-o", str(work / f"{name}.obj")],
                check=True,
            )
        shutil.copyfile(tools / "gsplnk.exe", work / "gsplnk.exe")
        shutil.copyfile(inputs / "answer-layout.cmd", work / "layout.cmd")
        (work / "run.bat").write_bytes(
            b"@echo off\r\ngsplnk -e START -o answer.out start.obj answer.obj layout.cmd > link.log\r\n"
        )
        run_dosbox(dosbox, work)
        outputs = {path.name.lower(): path for path in work.iterdir()}
        if "answer.out" not in outputs:
            raise RuntimeError(outputs["link.log"].read_text(errors="replace"))
        commands = ["L answer.out 0", "PC 1000", "RUN 24", "SMS 30", "SMI 2000 201F 31"]
        outputs = run_gspsim(dosbox, work, simulator, commands)
        state = outputs["smsfil.030"].read_text(encoding="ascii").splitlines()
        pc = int(state[0].split()[1], 16)
        a8 = int(state[1].split()[8], 16)
        memory = struct.unpack("<III", outputs["smifil.031"].read_bytes())
        expected = (0x10D0, 42, (0x2000, 0x201F, 42))
        if (pc, a8, memory) != expected:
            raise RuntimeError(f"Unexpected TMS34010 answer: {pc=:#x}, {a8=}, {memory=}")


if __name__ == "__main__":
    main(sys.argv[1], Path(sys.argv[2]).resolve())
