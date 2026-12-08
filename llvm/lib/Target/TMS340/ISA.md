# TMS340 instruction form inventory

Each form cites the processor manual and names the LLVM instruction
record and MC tests. The TI encoding is the reference for the test bytes.

## TMS34010

### `MOVK K, Rd`

`K` ranges from 1 through 32. An all-zero immediate field represents 32.
`Rd` is a register in either file, including the shared stack pointer.

The 16-bit word is `000110 KKKKK R DDDD`, stored low byte first. `R`
selects the register file (0 for A and 1 for B). `DDDD` selects the
register. TI specifies the operands and zero encoding in the
[TMS34010 User's Guide][guide], 1988, p. 12-161.

- LLVM instruction record [`TMS340::MOVK`][td].
- [Assembly and disassembly][round-trip] check an interior value and
  both endpoints against known bytes, then reassemble the printed text.
- [Operand diagnostics][invalid] reject 0 and 33.

[guide]: https://bitsavers.org/components/ti/TMS340xx/
[td]: TMS340.td
[round-trip]: ../../../test/MC/TMS340/movk.s
[invalid]: ../../../test/MC/TMS340/movk-invalid.s
