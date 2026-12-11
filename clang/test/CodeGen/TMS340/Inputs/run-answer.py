# Execute the compiled function after linking with the TI ABI startup.
import argparse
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


def read_gspsim_state(
    dosbox, work, simulator, image, registers, addresses, steps, report_cycles
):
    entry = struct.unpack_from("<I", image.read_bytes(), 36)[0]
    # The answer fixtures stop in a self-loop, including the longer O0
    # pointer round-trip cases.
    commands = [f"L {image.name} 0", f"PC {entry:X}"]
    if report_cycles:
        commands.append("Z")
    commands.extend([f"RUN {steps}", "SMS 30"])
    commands.extend(
        f"SMI {addr:X} {addr + 31:X} {index}"
        for index, addr in enumerate(addresses, 31)
    )
    outputs = run_gspsim(dosbox, work, simulator, commands)
    state = outputs["smsfil.030"].read_text(encoding="ascii").splitlines()
    status = state[0].split()
    if report_cycles:
        print(f"GSPSIM cycles: {int(status[4], 16)}")
    words = [int(word, 16) for word in state[1].split()]
    regs = {"PC": int(status[1], 16), "SP": words[15],
            "ST": int(status[0], 16)}
    regs.update((f"A{i}", value) for i, value in enumerate(words[:15]))
    regs.update((f"B{i}", value) for i, value in enumerate(words[16:]))
    values = []
    for index, addr in enumerate(addresses, 31):
        lo, hi, value = struct.unpack(
            "<III", outputs[f"smifil.{index:03d}"].read_bytes()
        )
        if (lo, hi) != (addr, addr + 31):
            raise RuntimeError(f"Unexpected GSPSIM memory range: {lo:X}..{hi:X}")
        values.append(value)
    return (*(regs[name] for name in registers), *values)


def main(cpu, mc, answer, global_result=None, callee=None, narrow=False,
         probe=None, layout_file=None, library=None, steps=2048,
         image_output=None, cxx_sysroot=None, report_cycles=False,
         link_only=False, link_input=(), extended_stack=False):
    inputs = Path(__file__).resolve().parent
    tools = Path(os.environ["TMS340_TI_TOOLS"]).resolve()
    dosbox = Path(os.environ["TMS340_DOSBOX"]).resolve()
    fixture = "answer"
    layout = "answer"
    link_options = "-e START"
    if global_result is not None or narrow:
        fixture = layout = "global"
        link_options = "-c"
    elif callee is not None:
        fixture = "call"
    if cxx_sysroot is not None:
        fixture = layout = "cxx"
        link_options = "-c -e START"
        library = cxx_sysroot / "lib" / "builtins.lib"
    if extended_stack and fixture != "answer":
        raise ValueError("--extended-stack requires the answer startup fixture")
    sources = [(inputs / f"{fixture}-start.s", "start"), (answer, "answer")]
    if callee is not None:
        sources.append((callee, "callee"))
    if narrow:
        sources.append((inputs / "narrow-check.s", "probe"))
    if probe is not None:
        sources.append((probe, "extra"))
    sources.extend((path, f"input{i}") for i, path in enumerate(link_input))
    if cxx_sysroot is not None:
        sources.insert(1, (cxx_sysroot / "lib" / "crtbegin.obj", "crtbegin"))
        sources.append((cxx_sysroot / "lib" / "crtend.obj", "crtend"))
    with tempfile.TemporaryDirectory(prefix="tms340-answer-", dir=answer.parent) as folder:
        work = Path(folder)
        for src, name in sources:
            obj = work / f"{name}.obj"
            if src.suffix.lower() in (".o", ".obj"):
                shutil.copyfile(src, obj)
            else:
                flags = []
                if name == "start" and extended_stack:
                    flags.append("--defsym=TMS340_TEST_EXTENDED_STACK=1")
                subprocess.run(
                    [mc, "-triple=tms340", f"-mcpu={cpu}", "-filetype=obj",
                     *flags, str(src), "-o", str(obj)],
                    check=True,
                )
        shutil.copyfile(tools / "gsplnk.exe", work / "gsplnk.exe")
        shutil.copyfile(layout_file or inputs / f"{layout}-layout.cmd",
                        work / "layout.cmd")
        objects = " ".join(f"{name}.obj" for _, name in sources)
        if library is not None:
            shutil.copyfile(library, work / "builtins.lib")
            objects += " -lbuiltins.lib"
        command = f"gsplnk {link_options} -o answer.out {objects} layout.cmd > link.log"
        (work / "run.bat").write_bytes(f"@echo off\r\n{command}\r\n".encode("ascii"))
        run_dosbox(dosbox, work)
        outputs = {path.name.lower(): path for path in work.iterdir()}
        if "answer.out" not in outputs:
            raise RuntimeError(outputs["link.log"].read_text(errors="replace"))
        image = outputs["answer.out"]
        if link_only:
            shutil.copyfile(image, image_output)
            return
        symbols = linked_symbols(image)
        addresses = [symbols["RESULT"]]
        result = 42
        if global_result is not None:
            result = global_result
            addresses.append(symbols["_counter"])
            if symbols["_counter"] % 32:
                raise RuntimeError("The linked counter is not 32-bit aligned")
        registers = ("PC", "A8", "A13", "A14", "SP")
        expected = (symbols["DONE"], result, 0x3700, 0x3800,
                    0x7000 if extended_stack else 0x4000)
        if fixture == "call":
            registers += ("A0", "A1", "A2", "A7", "A9", "B0", "B7", "B14")
            expected += (8, 9, 10, 11, 12, 13, 14, 15)
            addresses.extend(symbols[name] for name in ("TOASM", "TWICE", "ORDER"))
        memory = (result,) * len(addresses)
        if narrow:
            names = ("_schar", "_uchar", "_sshort", "_ushort")
            if any(symbols[name] % 16 for name in names):
                raise RuntimeError("Unaligned TI byte or halfword global")
            addresses.extend(symbols[name] for name in (*names, "_counter", "MID_F1"))
            memory += (0xA581, 0xA501, 0x8001, 1, 18, 0)
            registers += ("ST",)
            expected += (0,)
        if cpu == "tms34010":
            simulator = Path(os.environ["TMS340_GSPSIM"]).resolve()
            state = read_gspsim_state(
                dosbox, work, simulator, image, registers, addresses, steps,
                report_cycles
            )
        else:
            mame = Path(os.environ["TMS340_MAME"]).resolve()
            state = run_mame_image(mame, work, image, registers, addresses)

        if narrow:
            # The low six status bits are volatile field 0. Check FS1/FE1
            # and the low word of each narrow value, including byte padding.
            status_index = len(registers) - 1
            reg_state, values = state[:status_index], state[status_index + 1:]
            state = (*reg_state, state[status_index] & 0xFC0,
                     values[0], *(value & 0xFFFF for value in values[1:5]),
                     *values[5:])
        expected += memory
        if state != expected:
            raise RuntimeError(f"Unexpected {cpu} answer state: {state} != {expected}")
        if image_output is not None:
            shutil.copyfile(image, image_output)


if __name__ == "__main__":
    parser = argparse.ArgumentParser()
    parser.add_argument("cpu", choices=["tms34010", "tms34020"])
    parser.add_argument("mc")
    parser.add_argument("answer", type=lambda name: Path(name).resolve())
    parser.add_argument("global_result", nargs="?", type=int)
    parser.add_argument("--callee", type=lambda name: Path(name).resolve())
    parser.add_argument("--narrow", action="store_true")
    parser.add_argument("--probe", type=lambda name: Path(name).resolve())
    parser.add_argument("--link-input", action="append", default=[],
                        type=lambda name: Path(name).resolve())
    parser.add_argument("--layout-file", type=lambda name: Path(name).resolve())
    parser.add_argument("--library", type=lambda name: Path(name).resolve())
    parser.add_argument("--steps", type=int, default=2048)
    parser.add_argument("--image-output", type=lambda name: Path(name).resolve())
    parser.add_argument("--extended-stack", action="store_true",
                        help="give nested runtime calls extra system stack space")
    parser.add_argument("--link-only", action="store_true",
                        help="save the linked image without running a simulator")
    parser.add_argument("--cxx-sysroot", type=lambda name: Path(name).resolve())
    parser.add_argument("--report-cycles", action="store_true",
                        help="report GSPSIM clock cycles after --steps")
    args = parser.parse_args()
    if args.link_only and args.image_output is None:
        parser.error("--link-only requires --image-output")
    if args.report_cycles and args.cpu != "tms34010":
        parser.error("--report-cycles requires tms34010")
    main(**vars(args))
