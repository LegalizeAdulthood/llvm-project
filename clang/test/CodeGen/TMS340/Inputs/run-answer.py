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


def linked_symbols(image):
    data = image.read_bytes()
    offset, count = struct.unpack_from("<II", data, 8)
    symbols = {}
    index = 0
    while index < count:
        name, value, section, _, _, aux = struct.unpack_from(
            "<8sIhHBB", data, offset + index * 18
        )
        if section > 0 and name[0]:
            symbols[name.rstrip(b"\0").decode("ascii")] = value
        index += 1 + aux
    return symbols


def read_gspsim_state(dosbox, work, simulator, image, addresses):
    entry = struct.unpack_from("<I", image.read_bytes(), 36)[0]
    commands = [f"L {image.name} 0", f"PC {entry:X}", "RUN 64", "SMS 30"]
    commands.extend(
        f"SMI {addr:X} {addr + 31:X} {index}"
        for index, addr in enumerate(addresses, 31)
    )
    outputs = run_gspsim(dosbox, work, simulator, commands)
    state = outputs["smsfil.030"].read_text(encoding="ascii").splitlines()
    pc = int(state[0].split()[1], 16)
    regs = [int(word, 16) for word in state[1].split()]
    values = []
    for index, addr in enumerate(addresses, 31):
        lo, hi, value = struct.unpack(
            "<III", outputs[f"smifil.{index:03d}"].read_bytes()
        )
        if (lo, hi) != (addr, addr + 31):
            raise RuntimeError(f"Unexpected GSPSIM memory range: {lo:X}..{hi:X}")
        values.append(value)
    return pc, regs[8], regs[13], regs[14], regs[15], *values


def main(cpu, mc, answer, global_result=None):
    inputs = Path(__file__).resolve().parent
    tools = Path(os.environ["TMS340_TI_TOOLS"]).resolve()
    dosbox = Path(os.environ["TMS340_DOSBOX"]).resolve()
    fixture = "answer" if global_result is None else "global"
    link_options = "-e START" if global_result is None else "-c"
    with tempfile.TemporaryDirectory(prefix="tms340-answer-", dir=answer.parent) as folder:
        work = Path(folder)
        for src, name in ((inputs / f"{fixture}-start.s", "start"), (answer, "answer")):
            subprocess.run(
                [mc, "-triple=tms340", f"-mcpu={cpu}", "-filetype=obj",
                 str(src), "-o", str(work / f"{name}.obj")],
                check=True,
            )
        shutil.copyfile(tools / "gsplnk.exe", work / "gsplnk.exe")
        shutil.copyfile(inputs / f"{fixture}-layout.cmd", work / "layout.cmd")
        command = (
            f"gsplnk {link_options} -o answer.out start.obj answer.obj layout.cmd"
            " > link.log"
        )
        (work / "run.bat").write_bytes(f"@echo off\r\n{command}\r\n".encode("ascii"))
        run_dosbox(dosbox, work)
        outputs = {path.name.lower(): path for path in work.iterdir()}
        if "answer.out" not in outputs:
            raise RuntimeError(outputs["link.log"].read_text(errors="replace"))
        image = outputs["answer.out"]
        symbols = linked_symbols(image)
        addresses = [symbols["RESULT"]]
        result = 42
        if global_result is not None:
            result = global_result
            addresses.append(symbols["_counter"])
            if symbols["_counter"] % 32:
                raise RuntimeError("The linked counter is not 32-bit aligned")
        if cpu == "tms34010":
            simulator = Path(os.environ["TMS340_GSPSIM"]).resolve()
            state = read_gspsim_state(dosbox, work, simulator, image, addresses)
        else:
            mame = Path(os.environ["TMS340_MAME"]).resolve()
            registers = ("PC", "A8", "A13", "A14", "SP")
            state = run_mame_image(mame, work, image, registers, addresses)

        # PC at DONE, integer result in A8, both stacks and FP restored,
        # and the result stored by the assembly caller at RESULT.
        expected = (symbols["DONE"], result, 0x3700, 0x3800, 0x4000,
                    *[result for addr in addresses])
        if state != expected:
            raise RuntimeError(f"Unexpected {cpu} answer state: {state} != {expected}")


if __name__ == "__main__":
    cpu, mc, answer, *global_result = sys.argv[1:]
    main(cpu, mc, Path(answer).resolve(), *(int(value) for value in global_result))
