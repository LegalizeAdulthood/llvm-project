# Execute a linked TI COFF image on MAME's TMS34020 with synthetic boot ROMs.
import os
import struct
import subprocess
from xml.etree import ElementTree


def _run_mame(mame, work, *args):
    return subprocess.run(
        [str(mame), "btoads", "-noreadconfig", "-nowriteconfig", *args],
        cwd=work, capture_output=True, text=True, encoding="utf-8",
        creationflags=subprocess.CREATE_NO_WINDOW if os.name == "nt" else 0,
        timeout=45, check=True,
    )


def _write_boot_roms(mame, work, trap1=0):
    # Boot into a self-loop at FFFFFFA0, leaving FFFFFFC0 for TRAP 1.
    # The program ROMs hold the low and high halves of each 32-bit word.
    xml = _run_mame(mame, work, "-listxml").stdout
    roms = work / "roms" / "btoads"
    roms.mkdir(parents=True)
    for rom in ElementTree.fromstring(xml).findall("machine/rom"):
        name = rom.attrib["name"]
        data = bytearray(int(rom.attrib["size"]))
        if name == "btc0-p0.u120":
            struct.pack_into("<HHH", data, len(data) - 6,
                             0xC0FF, trap1 & 0xFFFF, 0xFFA0)
        elif name == "btc0-p1.u121":
            struct.pack_into("<HH", data, len(data) - 4, trap1 >> 16, 0xFFFF)
        (roms / name).write_bytes(data)


def run_mame_image(mame, work, image, registers, addresses):
    payload = image.read_bytes()
    entry = struct.unpack_from("<I", payload, 36)[0]
    count = struct.unpack_from("<H", payload, 2)[0]
    section = struct.Struct("<8sIIIIIIHHHBB")
    commands = [
        'local machine = manager.machine',
        'local cpu = machine.devices[":maincpu"]',
        'local mem = cpu.spaces["program"]',
    ]
    trap1 = 0
    for i in range(count):
        name, _, addr, bits, raw, *_ = section.unpack_from(
            payload, 48 + i * section.size
        )
        if not raw:
            continue
        data = payload[raw:raw + (bits + 7) // 8]
        if name.rstrip(b"\0") == b".trap":
            if addr != 0xFFFFFFC0 or bits != 32:
                raise RuntimeError("Expected one 32-bit TRAP 1 vector")
            trap1, = struct.unpack("<I", data)
            continue
        for word_index, (word,) in enumerate(struct.iter_unpack("<H", data)):
            commands.append(f"mem:write_u16({addr + 16 * word_index}, {word})")
    _write_boot_roms(mame, work, trap1)
    registers = ", ".join(f'"{reg}"' for reg in registers)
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
        f'    for _, reg in ipairs({{{registers}}}) do',
        '        table.insert(state, cpu.state[reg].value)',
        '    end',
        *[f'    table.insert(state, read_long({addr}))' for addr in addresses],
        '    print("TMS340: " .. table.concat(state, " "))',
        '    machine:exit()',
        'end, "frame")',
    ])
    script = work / "probe.lua"
    script.write_bytes(("\r\n".join(commands) + "\r\n").encode("ascii"))
    result = _run_mame(
        mame, work, "-rompath", str(work / "roms"), "-skip_gameinfo",
        "-video", "none", "-sound", "none", "-nothrottle",
        "-seconds_to_run", "2", "-autoboot_delay", "0",
        "-autoboot_script", str(script),
    )
    for line in result.stdout.splitlines():
        if line.startswith("TMS340: "):
            return tuple(int(value) for value in line.split()[1:])
    raise RuntimeError(f"MAME did not report the TMS340 state:\n{result.stdout}")
