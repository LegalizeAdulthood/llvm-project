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
Compiler-generated C/C++ debug information is pending. See the
[TI COFF records and linkage tests][coff].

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
[coff]: ISA.md#ti-coff-object-files
[elf-machines]: https://gabi.xinuos.com/elf/a-emachine.html
