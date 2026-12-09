# TMS340 compiler builtins

Build the tools with TMS340 enabled. Set `TMS340_TI_TOOLS` to the
directory containing TI GSPAR and `TMS340_DOSBOX` to DOSBox-X. Run
`build.py` with `--sysroot PATH` and, if needed, `--clang PATH` and
`--llvm-mc PATH` to select the tools. The script installs
`lib/builtins.lib` and `include/tms340/builtins.h` in that sysroot.

The archive contains integer and software IEEE floating-point helpers
for the common TMS34010/TMS34020 instruction set. It uses TI COFF. Pass `-lbuiltins.lib` to GSPLNK after the files referencing
these helpers, with the sysroot's `lib` directory on the module search
path. Include the sysroot's `include` directory to use the helper
declarations from C or C++.

See [ABI.md](../../../../llvm/lib/Target/TMS340/ABI.md) for argument,
result, and pointer conventions.
