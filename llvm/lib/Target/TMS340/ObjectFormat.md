# TMS340 object and load image format

## TI COFF

Clang's integrated path emits TI COFF with the same encoder, fixups,
and writer used by `llvm-mc`. Select the CPU when compiling, assembling
the startup, and any other inputs to the TI linker.

```text
clang --target=tms340-unknown-none -mcpu=tms34010 -c answer.c -o answer.obj
llvm-mc -triple=tms340 -mcpu=tms34010 -filetype=obj start.s -o start.obj
```

Use TI GSPLNK with the startup object, compiler output, and your linker
command file. Clang can also emit TI-syntax assembly with `-S` for
assembly in a separate step. The native compiler uses static relocation.
The integrated assembler is required for `clang -c` native output.
Clang `-g` emits [C debug information](ABI.md#c-debug-information) in
the same TI COFF format as assembly source. See the
[TI COFF records and linkage tests][coff].

## Freestanding C

The executable tests cover scalar and aggregate calls, recursion, function
pointers, varargs, initialized and zero-initialized data, packed fields,
volatile device accesses, inline assembly, integer and software
floating-point arithmetic, and byte copy, move, and fill operations.
See [the C ABI](ABI.md) for type layout and calling conventions.

[Build the runtime archive][builtins] into a target sysroot. Compile the
application with that `--sysroot`. Use `-isystem <sysroot>/include`
for the runtime declarations. Assemble the startup with `llvm-mc`,
then pass it and the native objects to GSPLNK with the linker command
file and `-lbuiltins.lib` after the objects that reference its helpers.
Set the linker module search path to `<sysroot>/lib`. The common runtime
archive works on both CPUs. The application supplies startup and
performs zero initialization and TI ROM-model `.cinit` processing.
It also supplies any additional C library or operating system services.

Clang diagnoses atomic operations and fences that require native code,
thread-local storage, dynamic stack allocation, and PIC. Keep addresses
within the static ABI and use fixed-size stack storage. The LLVM IR
output mode remains available for atomic IR.

## Freestanding C++

Use the sysroot runtime and pass `crtbegin.obj` before the C++ objects
and `crtend.obj` after them. Map `.pinit` to loadable memory along
with the code and the TI `.cinit` data. The board startup calls the C++
initialization and finalization hooks around the application.
[Startup and linker instructions][builtins]

## Full LTO

Compile every participating C or C++ translation unit for the same CPU.
Run LLVM full LTO before the native TI link.

```sh
clang --target=tms340-unknown-none -mcpu=tms34020 -ffreestanding \
  -O2 -flto=full -c app.c -o app.bc
clang --target=tms340-unknown-none -mcpu=tms34020 -ffreestanding \
  -O2 -flto=full -c data.c -o data.bc
llvm-lto -O2 --lto-freestanding --exported-symbol=_answer \
  -o app.obj app.bc data.bc
```

Use the TI COFF spelling with `--exported-symbol` for each bitcode symbol
referenced by native startup, assembly, or libraries. LLVM checks input
CPUs, ABI and data layouts before optimizing. Pass the resulting TI COFF
object to GSPLNK with the startup and linker command file. Place
`-lbuiltins.lib` after objects that reference runtime helpers.

The LLVM linker API also emits TI COFF with static relocation.
`llvm-lto2 run` takes `-relocation-model=static` and an explicit resolution
for every input symbol. GSPLNK accepts native objects and archives.
Clang's driver cannot send bitcode to a TI linker plugin.

Full LTO supports freestanding static native code. PIC, TLS, exceptions,
ThinLTO and fat LTO are unsupported. The application supplies any hosted
library services it uses. Source-level debugging of optimized LTO output
is unverified.

## Measuring generated code

The rotate-and-subtract benchmark performs 47 rounds from a volatile
seed. Its computed word must be `0x663c26dd` for the linked image to
return 42. Both TMS340 CPUs use `SUBK` for subtraction by 1 through 32
when SelectionDAG represents it as addition of a negative constant.

| Measurement | Baseline | SUBK | SUBK and DSJS |
| --- | ---: | ---: | ---: |
| Benchmark TI COFF `.text` bytes, both CPUs | 78 | 70 | 64 |
| TMS34010 instructions from START to DONE | 354 | 260 | 166 |
| TMS34010 GSPSIM clock cycles from START to DONE | 731 | 534 | 386 |

Run these commands from the source root with the built tools on PATH.
Set `TMS340_TI_TOOLS`, `TMS340_DOSBOX`, and `TMS340_GSPSIM` for the
TMS34010 run. The COFF dump reports `.text` in bits. Use the first
instruction count at which the image reaches `DONE` to exclude the
terminal loop from the timing.

```sh
clang --target=tms340-unknown-none -mcpu=tms34010 -ffreestanding \
  -O2 -fno-unroll-loops -c \
  clang/test/CodeGen/TMS340/Inputs/subtract-benchmark.c -o subtract.obj
python llvm/test/MC/TMS340/Inputs/print-ti-coff.py subtract.obj
python clang/test/CodeGen/TMS340/Inputs/run-answer.py \
  tms34010 llvm-mc subtract.obj --steps 166 --report-cycles
```

Build the baseline compiler at commit `de9c92aac39d` and use `--steps 354`.
Build at `9965ffe2097c` and use `--steps 260` to measure the SUBK change
on its own.
For TMS34020, set `TMS340_MAME`, substitute `tms34020` in the commands,
and omit `--steps` and `--report-cycles`. See the SMS command on page
11-111 of the 1987 [TI assembly tools guide][ti-guides] for the saved
clock field.

## TMS340 instruction selection benchmarks

The [kernels][tuning-kernels] and their [driver][tuning-driver] compile
separately with `-O2 -ffreestanding -fno-unroll-loops`. Link with
[tuning-layout.cmd][tuning-layout], the TI startup, and the target
runtime, as in the two `tuning-run` tests. Both CPUs must return 42.
Set `BENCH` when compiling the driver to isolate a workload.

| Optimization | CPU | Linked `.text` bytes | Instructions | Cycles |
| --- | --- | ---: | ---: | ---: |
| Load offset | 34010 | 1348 to 1340 | 2178 to 1983 | 5760 to 5623 |
| Store offset | 34010 | 1438 to 1430 | 3918 to 3723 | 11585 to 11446 |
| Native cursor | 34010 | 1404 to 1396 | 1181 to 921 | 2486 to 2217 |
| Postincrement load | 34010 | 1396 to 1394 | 921 to 856 | 2217 to 2210 |
| DSJ | 34010 | 1352 to 1348 | 4702 to 4574 | 6957 to 6820 |
| DSJS | 34010 | 1350 to 1348 | 4574 to 4574 | 6883 to 6820 |
| CMPK | 34020 | 982 to 974 | 3181 to 3181 | 6512 to 6314 |
| 32-byte copy | 34010 | 1530 to 1514 | 1722 to 1712 | 3959 to 3917 |

The paired runs use the same driver and change the named instruction
sequence in the kernel. Instruction counts stop on the first arrival
at `DONE`. Cycles come from GSPSIM on TMS34010 or MAME on TMS34020.

[tuning-kernels]:
  ../../../../clang/test/CodeGen/TMS340/Inputs/tuning-kernels.c
[tuning-driver]: ../../../../clang/test/CodeGen/TMS340/Inputs/tuning-main.c
[tuning-layout]:
  ../../../../clang/test/CodeGen/TMS340/Inputs/tuning-layout.cmd

## Experimental ELF load image

With `-mattr=-ti-coff`, `llvm-mc` emits little-endian ELF32 relocatable
objects with `EM_NONE`. Select `tms340` explicitly when disassembling.
[ELF machine registry][elf-machines]

The fixed-address path places one relocation-free `.text` section.
ELF file offsets, section sizes, section addresses, and Intel HEX load
addresses are in bytes. Multiply a load address by eight to obtain the
processor's bit address. Use an even byte address for instruction words.

These commands place `.text` at byte address `0x200` (TMS340 bit address
`0x1000`) and create the load image for a file containing `MOVK 5, B3`.

```text
llvm-mc -triple=tms340 -mattr=-ti-coff -filetype=obj movk.s -o movk.o
llvm-objcopy --change-section-address=.text=0x200 movk.o placed.o
llvm-objcopy -j .text -O ihex placed.o movk.hex
```

The Intel HEX data record contains bytes `b3 18` at byte address `0x200`.
[builtins]: ../../../../compiler-rt/lib/builtins/tms340/README.md
[coff]: ISA.md#ti-coff-object-files
[elf-machines]: https://gabi.xinuos.com/elf/a-emachine.html
[ti-guides]: https://bitsavers.org/components/ti/TMS340xx/
