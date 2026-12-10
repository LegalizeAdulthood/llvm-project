# TMS340 compiler builtins

Build the tools with TMS340 enabled. Set `TMS340_TI_TOOLS` to the
directory containing TI GSPAR and `TMS340_DOSBOX` to DOSBox-X. Run
`build.py` with `--sysroot PATH` and, if needed, `--clang PATH` and
`--llvm-mc PATH` to select the tools. The script installs
`lib/builtins.lib`, `lib/crtbegin.obj`, `lib/crtend.obj`, and the
`include/tms340/{builtins,cxx}.h` headers in that sysroot.

Clang emits the C members directly as TI COFF objects. The builder
assembles the hand-written multiplication member with `llvm-mc` and
packages everything with TI GSPAR.

The TI COFF archive contains integer, software IEEE floating-point, and
memory helpers for the common TMS34010/TMS34020 instruction set. The
`memcpy`, `memmove`, and `memset` routines take lengths in C bytes and
access one byte at a time, including at odd byte addresses.

Pass `-lbuiltins.lib` to GSPLNK after the files referencing these helpers,
with the sysroot's `lib` directory on the module search path. Include the
sysroot's `include` directory to use the helper declarations from C or
C++.

## C++ startup and shutdown

Link the board startup, `crtbegin.obj`, the application objects in
initialization order, `crtend.obj`, and `-lbuiltins.lib`, in that order.
Place `.pinit` in loadable memory in the GSPLNK command file. The
bookends delimit the constructor table, including an empty table.

Use `<tms340/cxx.h>` for `tms340_cxx_init` and `tms340_cxx_fini`.
Call init once after normal C startup and fini on orderly shutdown.
The static image has one destructor registry. It holds up to 32
registrations and returns failure if full. The runtime supplies no
heap. It supports C++ local statics compiled with
`-fno-threadsafe-statics`.

See [ABI.md](../../../../llvm/lib/Target/TMS340/ABI.md) for argument,
result, and pointer conventions.
