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
print(f"file size={len(data)}")
