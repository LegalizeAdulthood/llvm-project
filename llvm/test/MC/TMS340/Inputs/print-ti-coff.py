# Decode the TI file and section headers from Appendix A for MC tests.
import struct
import sys
from pathlib import Path

data = Path(sys.argv[1]).read_bytes()
file_header = struct.Struct("<HHIIIHH")
section_header = struct.Struct("<8sIIIIIIHHHBB")
magic, count, stamp, symbols, nsyms, opt_size, flags = file_header.unpack_from(data)
print(f"magic={magic:04x} sections={count} timestamp={stamp} symbols={symbols} "
      f"count={nsyms} optional={opt_size} flags={flags:04x}")

for i in range(count):
    offset = file_header.size + opt_size + i * section_header.size
    name, paddr, vaddr, bits, raw, rel, line, nrel, nline, secflags, reserved, page = (
        section_header.unpack_from(data, offset)
    )
    print(f"{name.rstrip(bytes(1)).decode('ascii')} paddr={paddr} vaddr={vaddr} "
          f"bits={bits} raw={raw} reloc={rel}/{nrel} line={line}/{nline} "
          f"flags={secflags:04x} reserved={reserved} page={page}")
    if raw:
        print(f"  data {data[raw:raw + bits // 8].hex()}")
    for j in range(nrel):
        address, index, zero, kind = struct.unpack_from("<IHHH", data, rel + 10 * j)
        print(f"  reloc address={address} symbol={index} reserved={zero} type={kind:04x}")
if nsyms:
    symbol_entry = struct.Struct("<8sIhHBB")
    strings = symbols + nsyms * symbol_entry.size
    i = 0
    while i < nsyms:
        base = symbols + i * symbol_entry.size
        name, val, sec, ty, storage, aux = symbol_entry.unpack_from(data, base)
        if name[:4] == bytes(4):
            name_offset = strings + int.from_bytes(name[4:], "little")
            name = data[name_offset:data.index(0, name_offset)]
        name = name.rstrip(bytes(1)).decode("ascii")
        print(f"symbol {i} {name} value={val} section={sec} type={ty} "
              f"storage={storage} aux={aux}")
        if aux:
            start = base + symbol_entry.size
            print(f"  aux {data[start:start + aux * symbol_entry.size].hex()}")
        i += 1 + aux
    if strings < len(data):
        length = struct.unpack_from("<I", data, strings)[0]
        print(f"strings size={length} data={data[strings + 4:strings + length].hex()}")
print(f"file size={len(data)}")
