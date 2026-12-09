# Execute the compiled function after linking with the TI ABI startup.
import os
from pathlib import Path
import shutil
import struct
import subprocess
import sys
import tempfile

sys.path.insert(
    0, str(Path(__file__).resolve().parents[5] / "llvm/test/MC/TMS340/Inputs")
)
from ti_dosbox import run_dosbox, run_gspsim
from ti_mame import run_mame_image


def read_gspsim_state(dosbox, work, simulator, image):
    entry = struct.unpack_from("<I", image.read_bytes(), 36)[0]
    commands = [
        f"L {image.name} 0", f"PC {entry:X}", "RUN 24", "SMS 30", "SMI 2000 201F 31",
    ]
    outputs = run_gspsim(dosbox, work, simulator, commands)
    state = outputs["smsfil.030"].read_text(encoding="ascii").splitlines()
    pc = int(state[0].split()[1], 16)
    regs = [int(word, 16) for word in state[1].split()]
    lo, hi, result = struct.unpack("<III", outputs["smifil.031"].read_bytes())
    if (lo, hi) != (0x2000, 0x201F):
        raise RuntimeError(f"Unexpected GSPSIM memory range: {lo:X}..{hi:X}")
    return pc, regs[8], regs[13], regs[14], regs[15], result


def main(cpu, mc, answer):
    inputs = Path(__file__).resolve().parent
    tools = Path(os.environ["TMS340_TI_TOOLS"]).resolve()
    dosbox = Path(os.environ["TMS340_DOSBOX"]).resolve()
    with tempfile.TemporaryDirectory(prefix="tms340-answer-", dir=answer.parent) as folder:
        work = Path(folder)
        for src, name in ((inputs / "answer-start.s", "start"), (answer, "answer")):
            subprocess.run(
                [mc, "-triple=tms340", f"-mcpu={cpu}", "-filetype=obj",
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
        image = outputs["answer.out"]
        if cpu == "tms34010":
            simulator = Path(os.environ["TMS340_GSPSIM"]).resolve()
            state = read_gspsim_state(dosbox, work, simulator, image)
        else:
            mame = Path(os.environ["TMS340_MAME"]).resolve()
            registers = ("PC", "A8", "A13", "A14", "SP")
            state = run_mame_image(mame, work, image, registers, (0x2000,))

        # PC at DONE, integer result in A8, both stacks and FP restored,
        # and the result stored by the assembly caller at RESULT.
        expected = (0x10D0, 42, 0x3700, 0x3800, 0x4000, 42)
        if state != expected:
            raise RuntimeError(f"Unexpected {cpu} answer state: {state} != {expected}")


if __name__ == "__main__":
    cpu, mc, answer = sys.argv[1:]
    main(cpu, mc, Path(answer).resolve())
