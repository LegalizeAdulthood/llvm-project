# Assemble, link, and optionally execute the TI ABI probe.
import os
from pathlib import Path
import shutil
import struct
import subprocess
import sys
import tempfile
from xml.etree import ElementTree

from ti_dosbox import run_dosbox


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
    shutil.copyfile(simulator, work / "gspsim.exe")
    entry = struct.unpack_from("<I", image.read_bytes(), 36)[0]
    commands = [
        f"L {image.name} 0",
        f"PC {entry:X}",
        "RUN 96",
        "SMS 30",
        "SMI 2050 208F 31",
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


def run_mame(mame, work, *args):
    return subprocess.run(
        [str(mame), "btoads", "-noreadconfig", "-nowriteconfig", *args],
        cwd=work, capture_output=True, text=True, encoding="utf-8",
        creationflags=subprocess.CREATE_NO_WINDOW if os.name == "nt" else 0,
        timeout=45, check=True,
    )


def write_boot_roms(mame, work):
    # Use the machine's CPU and RAM map with synthetic reset code.
    # The program ROM lanes execute JRUC $ until the test transfers control.
    xml = run_mame(mame, work, "-listxml").stdout
    roms = work / "roms" / "btoads"
    roms.mkdir(parents=True)
    for rom in ElementTree.fromstring(xml).findall("machine/rom"):
        name = rom.attrib["name"]
        data = bytearray(int(rom.attrib["size"]))
        if name == "btc0-p0.u120":
            struct.pack_into("<HH", data, len(data) - 4, 0xC0FF, 0xFFC0)
        elif name == "btc0-p1.u121":
            struct.pack_into("<H", data, len(data) - 2, 0xFFFF)
        (roms / name).write_bytes(data)


def check_mame(mame, work, image):
    write_boot_roms(mame, work)
    payload = image.read_bytes()
    entry = struct.unpack_from("<I", payload, 36)[0]
    count = struct.unpack_from("<H", payload, 2)[0]
    section = struct.Struct("<8sIIIIIIHHHBB")
    commands = [
        'local machine = manager.machine',
        'local cpu = machine.devices[":maincpu"]',
        'local mem = cpu.spaces["program"]',
    ]
    for i in range(count):
        _, _, addr, bits, raw, *_ = section.unpack_from(payload, 48 + i * section.size)
        if not raw:
            continue
        data = payload[raw:raw + (bits + 7) // 8]
        for word_index, (word,) in enumerate(struct.iter_unpack("<H", data)):
            commands.append(f"mem:write_u16({addr + 16 * word_index}, {word})")
    commands.extend([
        f'cpu.state["PC"].value = {entry}',
        'local frames = 0',
        'emu.register_frame_done(function()',
        '    frames = frames + 1',
        '    if frames < 2 then return end',
        '    local function read_long(addr)',
        '        return mem:read_u16(addr) | (mem:read_u16(addr + 16) << 16)',
        '    end',
        '    local state = {}',
        '    for _, reg in ipairs({"PC", "A7", "A8", "A13", "A14", "SP"}) do',
        '        table.insert(state, cpu.state[reg].value)',
        '    end',
        '    table.insert(state, cpu.state["ST"].value & 0xfff)',
        '    table.insert(state, read_long(0x2050))',
        '    table.insert(state, read_long(0x2070))',
        '    print("ABI: " .. table.concat(state, " "))',
        '    machine:exit()',
        'end, "frame")',
    ])
    script = work / "probe.lua"
    script.write_bytes(("\r\n".join(commands) + "\r\n").encode("ascii"))
    result = run_mame(
        mame, work, "-rompath", str(work / "roms"), "-skip_gameinfo",
        "-video", "none", "-sound", "none", "-nothrottle",
        "-seconds_to_run", "2", "-autoboot_delay", "0",
        "-autoboot_script", str(script),
    )
    for line in result.stdout.splitlines():
        if line.startswith("ABI: "):
            check_probe(20, [int(value) for value in line.split()[1:]])
            return
    raise RuntimeError(f"MAME did not report the ABI probe state:\n{result.stdout}")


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
