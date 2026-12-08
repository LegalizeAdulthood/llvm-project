# TMS340 object and load image format

The assembler writes little-endian ELF32 relocatable objects. The ELF
registry has no TMS340 machine number, so these objects use `EM_NONE`.
Select `tms340` explicitly when disassembling. This is a provisional
object format for this toolchain. [ELF machine registry][elf-machines]

The fixed-address path places one relocation-free `.text` section.
ELF file offsets, section sizes, section addresses, and Intel HEX load
addresses are in bytes. Multiply a load address by eight to obtain the
processor's bit address. Use an even byte address for instruction words.

These commands place `.text` at byte address `0x200` (TMS340 bit address
`0x1000`) and create the load image for a file containing `MOVK 5, B3`.

```text
llvm-mc -triple=tms340 -filetype=obj movk.s -o movk.o
llvm-objcopy --change-section-address=.text=0x200 movk.o placed.o
llvm-objcopy -j .text -O ihex placed.o movk.hex
```

The Intel HEX data record contains bytes `b3 18` at byte address `0x200`.
Symbol resolution and relocation records require a later linker path.

[elf-machines]: https://gabi.xinuos.com/elf/a-emachine.html
