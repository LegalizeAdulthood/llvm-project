# TMS340 instruction form inventory

Each form cites the processor manual and names the LLVM instruction
record and MC tests. The TI encoding is the reference for the test bytes.

## Shared by TMS34010 and TMS34020

### `MOVK K, Rd`

`K` ranges from 1 through 32. An all-zero immediate field represents 32.
`Rd` is a register in either file, including the shared stack pointer.

The 16-bit word is `000110 KKKKK R DDDD`, stored low byte first. `R`
selects the register file (0 for A and 1 for B). `DDDD` selects the
register. Both TI manuals specify the same operands and encoding. See
p. 12-161 in the 1988 TMS34010 User's Guide and p. 13-169 in the August
1990 TMS34020 User's Guide (2564006-9721). [TI manuals][guides]

- LLVM instruction record [`TMS340::MOVK`][td].
- [Assembly and disassembly][round-trip] check an interior value and
  both endpoints against known bytes, then reassemble the printed text
  with each CPU selected.
- [Operand diagnostics][invalid] reject 0 and 33.

### `MOVE Rs, Rd`

Both registers are 32-bit. The 16-bit word is `010011 M SSSS R DDDD`,
stored low byte first. `R` selects the source register file (0 for A
and 1 for B). `M` is set when the destination uses the other file.
`SSSS` and `DDDD` select the registers within their respective files.

The stack pointer has two encodings. `SP` and `A15` select the A-file
encoding. `B15` selects the B-file encoding. The printer uses `SP`
and `B15` to preserve the encoding on reassembly.

See p. 12-126 in the 1988 TMS34010 User's Guide and p. 13-158 in the
August 1990 TMS34020 User's Guide (2564006-9721). [TI manuals][guides]

- LLVM instruction record [`TMS340::MOVErr`][td].
- [Assembly and disassembly][move] check all four bank combinations
  and both stack-pointer encodings on each CPU.
- [Operand diagnostics][move-invalid] reject registers outside either
  file and operands of the wrong kind.

[guides]: https://bitsavers.org/components/ti/TMS340xx/
[td]: TMS340.td
[round-trip]: ../../../test/MC/TMS340/movk.s
[invalid]: ../../../test/MC/TMS340/movk-invalid.s
[move]: ../../../test/MC/TMS340/move.s
[move-invalid]: ../../../test/MC/TMS340/move-invalid.s
