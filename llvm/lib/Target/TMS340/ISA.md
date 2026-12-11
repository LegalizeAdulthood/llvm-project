# TMS340 instruction form inventory

Each form cites the processor manual and names the LLVM instruction
record and MC tests. The TI encoding is the reference for the test bytes.
The [C ABI](ABI.md) specifies the compiler conventions and assembly
interoperability probes.

The [machine-readable inventory][isa-forms] maps the instructions in
SPVU001A chapter 12 and SPVU019 chapter 13 to TableGen records and
independent byte fixtures. The [coverage test][isa-coverage] checks
that every real record has a fixture for each CPU that implements it.
It assembles source, decodes the fixture bytes, checks the canonical
form and its reassembly, and exercises operand and CPU rejection.
The [relative jump fixture][jump-relative-conditions] covers all 16
conditions in both widths. The family tests cover additional
operand values, aliases, reserved words, and fixups.

[isa-forms]: ../../../test/MC/TMS340/Inputs/isa-forms.txt
[isa-coverage]: ../../../test/MC/TMS340/isa-coverage.test
[jump-relative-conditions]:
  ../../../test/MC/TMS340/jump-relative-conditions.s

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

### `MOVI IW, Rd [, W]` and `MOVI IL, Rd [, L]`

The short opcode is `00001001110 R DDDD` and is followed by one 16-bit
immediate word. The processor sign-extends the immediate. The long opcode
is `00001001111 R DDDD` and is followed by the low and then the high
immediate word. All words are stored low byte first.

An absolute immediate in the signed 16-bit range uses the short form by
default. `W` forces the short form and warns on truncation. `L` forces
the long form and sign-extends a 16-bit pattern, as in TI's example
`MOVI 0FFFFh, A0, L`. The printer adds `L` when a long immediate could
otherwise reassemble as a short instruction.

See pp. 12-159--12-160 in the 1988 TMS34010 User's Guide and
pp. 13-167--13-168 in the August 1990 TMS34020 User's Guide
(2564006-9721). [TI manuals][guides]

- LLVM instruction records [`TMS340::MOVIW` and `TMS340::MOVIL`][td].
- [Assembly and disassembly][movi] check both widths against known
  bytes and reassemble the printed text on both CPUs.
- [Operand diagnostics][movi-invalid] check range and selector errors.
  [Disassembly diagnostics][movi-truncated] check partial instructions.

### `ADD`, `ADDC`, `SUB`, `SUBB`, and `CMP` register forms

The TI syntax is `mnemonic Rs, Rd`. The word is `opcode SSSS R DDDD`
and is stored low byte first. `R` selects the file for both operands
(0 for A and 1 for B). A bare `SP` takes the other operand's file and
defaults to A when both operands are `SP`. `A15` and `B15` select their
respective encodings.

| Form | Opcode bits | LLVM record | TMS34010 page | TMS34020 page |
| --- | --- | --- | --- | --- |
| `ADD Rs, Rd` | `0100000` | [`ADDrr`][td] | 12-36 | 13-33 |
| `ADDC Rs, Rd` | `0100001` | [`ADDCrr`][td] | 12-37 | 13-34 |
| `SUB Rs, Rd` | `0100010` | [`SUBrr`][td] | 12-247 | 13-241 |
| `SUBB Rs, Rd` | `0100011` | [`SUBBrr`][td] | 12-248 | 13-242 |
| `CMP Rs, Rd` | `0100100` | [`CMPrr`][td] | 12-53 | 13-80 |

The arithmetic forms read and write `Rd`. `ADDC` adds the carry bit and
`SUBB` subtracts it as a borrow. `CMP` reads both registers and sets the
status flags from `Rd - Rs`. See the 1988 TMS34010 and August 1990
TMS34020 user's guides. [TI manuals][guides]

- [Assembly and disassembly][arith-reg] check both files, both
  stack-pointer encodings, and byte-preserving reassembly on each CPU.
- [Operand diagnostics][arith-reg-invalid] check mixed files and
  out-of-range register numbers.

### `ADDK K, Rd`, `SUBK K, Rd`, `INC Rd`, and `DEC Rd`

The word is `opcode KKKKK R DDDD`, stored low byte first. `R` selects
the destination register file. `K` ranges from 1 through 32, and
the zero field represents 32. Both instructions read and write `Rd`.

| Form | Opcode bits | LLVM record | TMS34010 page | TMS34020 page |
| --- | --- | --- | --- | --- |
| `ADDK K, Rd` | `000100` | [`ADDK`][td] | 12-40 | 13-37 |
| `SUBK K, Rd` | `000101` | [`SUBK`][td] | 12-251 | 13-245 |
| `INC Rd` | `000100` with `K=1` | [`ADDK`][td] | 12-91 | 13-134 |
| `DEC Rd` | `000101` with `K=1` | [`SUBK`][td] | 12-61 | 13-94 |

The printer uses `ADDK 1, Rd` and `SUBK 1, Rd` for the shared alias
encodings. See the 1988 TMS34010 and August 1990 TMS34020 user's
guides. [TI manuals][guides]

- [Assembly and disassembly][arith-compact] check immediate boundaries,
  alias equivalence, tied destinations, and reassembly on both CPUs.
- [Operand diagnostics][arith-compact-invalid] reject out-of-range
  immediates, invalid registers, and extra alias operands.

### `ADDI`, `SUBI`, and `CMPI` extended immediate forms

TI syntax is `mnemonic IW, Rd [, W]` or `mnemonic IL, Rd [, L]`.
The opcode word includes the five-bit destination encoding. The
extension words contain the immediate, low word first. `SUBI` and
`CMPI` store the one's complement of each extension word.

| Form | Opcode word base | LLVM record | TMS34010 page | TMS34020 page |
| --- | --- | --- | --- | --- |
| `ADDI IW, Rd` | `0B00h` | [`ADDIW`][td] | 12-38 | 13-35 |
| `ADDI IL, Rd` | `0B20h` | [`ADDIL`][td] | 12-39 | 13-36 |
| `SUBI IW, Rd` | `0BE0h` | [`SUBIW`][td] | 12-249 | 13-243 |
| `SUBI IL, Rd` | `0D00h` | [`SUBIL`][td] | 12-250 | 13-244 |
| `CMPI IW, Rd` | `0B40h` | [`CMPIW`][td] | 12-54 | 13-81 |
| `CMPI IL, Rd` | `0B60h` | [`CMPIL`][td] | 12-55 | 13-82 |

Width selection follows the `MOVI` rules above. `ADDI` and `SUBI`
read and write `Rd`. `CMPI` sets status flags from `Rd - immediate`.
See the 1988 TMS34010 and August 1990 TMS34020 user's guides.
[TI manuals][guides]

- [Assembly and disassembly][arith-extended] check both widths,
  complemented bytes, width selectors, and the MC operands on both CPUs.
- [Operand diagnostics][arith-extended-invalid] and [truncation
  diagnostics][arith-extended-truncated] cover invalid inputs.

### `ABS Rd`, `NEG Rd`, and `NEGB Rd`

Each instruction reads and writes one register. The opcode word is
stored low byte first, with the register file in bit 4 and the
register number in bits 3 through 0. `NEGB` subtracts the borrow bit
from the negated value.

| Form | Opcode word base | LLVM record | TMS34010 page | TMS34020 page |
| --- | --- | --- | --- | --- |
| `ABS Rd` | `0380h` | [`ABS`][td] | 12-35 | 13-32 |
| `NEG Rd` | `03A0h` | [`NEG`][td] | 12-168 | 13-178 |
| `NEGB Rd` | `03C0h` | [`NEGB`][td] | 12-169 | 13-179 |

See the 1988 TMS34010 and August 1990 TMS34020 user's guides.
[TI manuals][guides]

- [Assembly and disassembly][arith-unary] check both files, both
  stack-pointer encodings, tied destinations, and reassembly.
- [Operand diagnostics][arith-unary-invalid] check operand count,
  operand kind, and register bounds.

### `MPYS Rs, Rd` and `MPYU Rs, Rd`

The opcode word is stored low byte first and has the layout
`opcode SSSS R DDDD`. `R` selects a common register file for both
operands. `Rd` is read and written. The source field width is set by
FS1 and is an even number of bits from 2 through 32.

An even `Rd` receives the high half of the product and `Rd+1`
receives the low half. An odd `Rd` receives only the low half.
The paired form names only the first destination in assembly. TI
cautions that the encodable A14 and B14 pairs overwrite `SP`.

| Form | Opcode bits | LLVM record | TMS34010 page | TMS34020 page |
| --- | --- | --- | --- | --- |
| `MPYS Rs, Rd` | `0101110` | [`MPYSrr`][td] | 12-164 | 13-172 |
| `MPYU Rs, Rd` | `0101111` | [`MPYUrr`][td] | 12-166 | 13-175 |

See the 1988 TMS34010 and August 1990 TMS34020 user's guides.
[TI manuals][guides]

- [Assembly and disassembly][arith-multiply] check both register files,
  destination parities, stack-pointer encodings, and operand order.
- [Operand diagnostics][arith-multiply-invalid] check mixed files,
  register bounds, and extra operands.

### `DIVS Rs, Rd` and `DIVU Rs, Rd`

The opcode word is stored low byte first and has the layout
`opcode SSSS R DDDD`. `R` selects a common register file for both
operands. The divisor is in `Rs`.

An even `Rd` is the high half of the dividend and `Rd+1` is the low
half. The quotient goes to `Rd` and the remainder to `Rd+1`. An odd
`Rd` is the entire dividend and receives only the quotient. Assembly
names just `Rs` and `Rd`. The assembler warns for A14 and B14 because
the implicit remainder destination is `SP`.

| Form | Opcode bits | LLVM record | TMS34010 page | TMS34020 page |
| --- | --- | --- | --- | --- |
| `DIVS Rs, Rd` | `0101100` | [`DIVSrr`][td] | 12-63 | 13-96 |
| `DIVU Rs, Rd` | `0101101` | [`DIVUrr`][td] | 12-65 | 13-98 |

See the 1988 TMS34010 and August 1990 TMS34020 user's guides.
[TI manuals][guides]

- [Assembly and disassembly][arith-divide] check both files, both
  destination parities, the stack-pointer warning, and byte round trips.
- [Operand diagnostics][arith-divide-invalid] check mixed files,
  register bounds, and extra operands.

### Signed and unsigned remainder

`MODS Rs, Rd` and `MODU Rs, Rd` take two registers in the same file.
`Rs` is the divisor. The tied `Rd` holds the 32-bit dividend on input and
the remainder on output, for either destination parity. With `MODS`
the remainder takes the sign of the dividend. The low nine bits of
the opcode words `0x6c00` and `0x6e00` hold `SSSS R DDDD`.

The TI TMS34010 User's Guide covers these forms on pp. 12-113 and
12-114 and the TI TMS34020 User's Guide on pp. 13-152 and 13-153.
Both CPUs are checked by [arith-remainder.s][remainder] and
[arith-remainder-invalid.s][remainder-invalid].

[remainder]: ../../../test/MC/TMS340/arith-remainder.s
[remainder-invalid]: ../../../test/MC/TMS340/arith-remainder-invalid.s

### Register logic

`AND`, `ANDN`, `OR`, and `XOR` take `Rs, Rd` from one register file.
Their words end in `SSSS R DDDD`. `NOT` takes one register and its word
ends in `R DDDD`. Each form reads and writes `Rd` and sets Z according
to the result. The assembler accepts `CLR Rd` for `XOR Rd, Rd`, which
is the spelling used by the printer.

| Form | Base word | LLVM record | TMS34010 page | TMS34020 page |
| --- | --- | --- | --- | --- |
| `AND Rs, Rd` | `0x5000` | [`ANDrr`][td] | 12-42 | 13-40 |
| `ANDN Rs, Rd` | `0x5200` | [`ANDNrr`][td] | 12-44 | 13-42 |
| `OR Rs, Rd` | `0x5400` | [`ORrr`][td] | 12-172 | 13-182 |
| `XOR Rs, Rd` | `0x5600` | [`XORrr`][td] | 12-255 | 13-266 |
| `NOT Rd` | `0x03e0` | [`NOT`][td] | 12-171 | 13-181 |
| `CLR Rd` | `0x5600` | [`XORrr`][td] | 12-51 | 13-57 |

Both CPUs are covered by the [byte round trips][logic-reg] and
[operand diagnostics][logic-reg-invalid]. [TI manuals][guides]

[logic-reg]: ../../../test/MC/TMS340/logic-reg.s
[logic-reg-invalid]: ../../../test/MC/TMS340/logic-reg-invalid.s

### Long-immediate logic

Each form uses a six-byte instruction. The first word ends in
`R DDDD`, followed by the low and high words of the encoded immediate.
The assembler accepts signed and unsigned 32-bit literals. The printer
uses signed decimal and the two-operand spelling for every value.
Each form reads and writes `Rd` and sets Z according to the result.

| Form | Base word | LLVM record | TMS34010 page | TMS34020 page |
| --- | --- | --- | --- | --- |
| `ANDI IL, Rd` | `0x0b80` | [`ANDI`][td] | 12-43 | 13-41 |
| `ANDNI IL, Rd` | `0x0b80` | [`ANDI`][td] | 12-45 | 13-43 |
| `ORI IL, Rd` | `0x0ba0` | [`ORI`][td] | 12-173 | 13-183 |
| `XORI IL, Rd` | `0x0bc0` | [`XORI`][td] | 12-256 | 13-267 |

`ANDI` complements the literal before encoding. `ANDNI` stores the
literal directly. The printer represents the shared encoding with
`ANDI` and the complement of the stored bits. `ORI` and `XORI` encode
the literal directly. [TI manuals][guides]

Both CPUs are covered by [byte round trips][logic-imm],
[operand diagnostics][logic-imm-invalid], and
[truncated instruction checks][logic-imm-truncated].

[logic-imm]: ../../../test/MC/TMS340/logic-imm.s
[logic-imm-invalid]: ../../../test/MC/TMS340/logic-imm-invalid.s
[logic-imm-truncated]: ../../../test/MC/TMS340/logic-imm-truncated.txt

### Register-count shifts

The single word ends in `SSSS R DDDD`. `Rs` supplies the shift count
and `Rd` is read and written. Both registers must be in the file
selected by `R`. Left shifts use the low five bits of `Rs`. Right
shifts use the five-bit two's complement of those bits at execution.

| Form | Base word | LLVM record | TMS34010 page | TMS34020 page |
| --- | --- | --- | --- | --- |
| `SLA Rs, Rd` | `0x6000` | [`SLArr`][td] | 12-240 | 13-234 |
| `SLL Rs, Rd` | `0x6200` | [`SLLrr`][td] | 12-242 | 13-236 |
| `SRA Rs, Rd` | `0x6400` | [`SRArr`][td] | 12-244 | 13-238 |
| `SRL Rs, Rd` | `0x6600` | [`SRLrr`][td] | 12-246 | 13-240 |

Both CPUs are covered by [byte round trips][shift-reg] and
[operand diagnostics][shift-reg-invalid]. [TI manuals][guides]

[shift-reg]: ../../../test/MC/TMS340/shift-reg.s
[shift-reg-invalid]: ../../../test/MC/TMS340/shift-reg-invalid.s

### Immediate-count shifts

The single word ends in `KKKKK R DDDD` and reads and writes `Rd`.
TI syntax takes an absolute count from 0 through 31. Left shifts
store the count directly. Right shifts store its five-bit two's
complement. A zero field means a zero shift in all four encodings.

The assembler warns and retains the low five bits for counts above
31, as documented by TI. It rejects negative counts and unresolved
expressions. The printer shows the effective count.

| Form | Base word | LLVM record | TMS34010 page | TMS34020 page |
| --- | --- | --- | --- | --- |
| `SLA K, Rd` | `0x2000` | [`SLAri`][td] | 12-239 | 13-233 |
| `SLL K, Rd` | `0x2400` | [`SLLri`][td] | 12-241 | 13-235 |
| `SRA K, Rd` | `0x2800` | [`SRAri`][td] | 12-243 | 13-237 |
| `SRL K, Rd` | `0x2c00` | [`SRLri`][td] | 12-245 | 13-239 |

Both CPUs are covered by [byte round trips][shift-imm] and
[operand diagnostics][shift-imm-invalid]. [TI manuals][guides]

[shift-imm]: ../../../test/MC/TMS340/shift-imm.s
[shift-imm-invalid]: ../../../test/MC/TMS340/shift-imm-invalid.s

### Rotate left

Both forms read and write `Rd`. The register form uses the low five
bits of `Rs` as the rotate count. Its word ends in `SSSS R DDDD` and
both registers must be in the file selected by `R`. The immediate
form ends in `KKKKK R DDDD` and stores the count directly, including
zero. Counts above 31 warn and truncate to five bits as TI documents.
The assembler requires an absolute count and rejects negative counts.

| Form | Base word | LLVM record | TMS34010 page | TMS34020 page |
| --- | --- | --- | --- | --- |
| `RL K, Rd` | `0x3000` | [`RLri`][td] | 12-234 | 13-222 |
| `RL Rs, Rd` | `0x6800` | [`RLrr`][td] | 12-235 | 13-223 |

Both CPUs are covered by [byte round trips][rotate] and
[operand diagnostics][rotate-invalid]. [TI manuals][guides]

[rotate]: ../../../test/MC/TMS340/rotate.s
[rotate-invalid]: ../../../test/MC/TMS340/rotate-invalid.s

### Register bit tests

Both forms read `Rd` and update only Z. The register form takes the
bit index from the low five bits of `Rs` and requires both registers
to share one file. Its word ends in `SSSS R DDDD`. The constant form
stores the one's complement of the bit index in bits 9-5. A zero
field selects bit 31, and bits 4-0 select the register.

The assembler requires an absolute expression for the constant. It
warns and truncates indices above 31 to five bits before complementing
them, as TI documents. It rejects negative indices.

| Form | Base word | LLVM record | TMS34010 page | TMS34020 page |
| --- | --- | --- | --- | --- |
| `BTST K, Rd` | `0x1c00` | [`BTSTri`][td] | 12-46 | 13-46 |
| `BTST Rs, Rd` | `0x4a00` | [`BTSTrr`][td] | 12-47 | 13-47 |

Both CPUs are covered by [byte round trips][btst] and
[operand diagnostics][btst-invalid]. [TI manuals][guides]

[btst]: ../../../test/MC/TMS340/btst.s
[btst-invalid]: ../../../test/MC/TMS340/btst-invalid.s

### First-set-bit scans

Both forms use `Rs, Rd` from one register file. The word ends in
`SSSS R DDDD`. `LMO` writes the count of leading zeros for nonzero
`Rs`. `RMO` writes the count of trailing zeros for nonzero `Rs`.
Both write zero when `Rs` is zero and set Z according to whether
`Rs` was zero. `RMO` requires the TMS34020 feature.

| Form | Base word | LLVM record | TMS34010 page | TMS34020 page |
| --- | --- | --- | --- | --- |
| `LMO Rs, Rd` | `0x6a00` | [`LMOrr`][td] | 12-108 | 13-147 |
| `RMO Rs, Rd` | `0x7a00` | [`RMOrr`][td] | - | 13-224 |

The [round-trip tests][bit-scan] cover the encodings and CPU selection.
[Operand diagnostics][bit-scan-invalid] cover register files and
malformed operands. [TI manuals][guides]

Clang's `__builtin_tms340_rmo(unsigned)` requires `-mcpu=tms34020`
and a nonzero input. For portable code, `__builtin_ctz(x)` has the same
nonzero contract. It selects `RMO` on TMS34020. On TMS34010, it isolates
the lowest set bit with `x & -x` and computes its index with
`31 ^ LMO(x & -x)`. Use `x ? __builtin_ctz(x) : 32` for a result
defined on zero.

For an out-of-line `return __builtin_ctz(x)` at `-O2` with
`x = 0x80000000`, all versions returned 31. Size is the TI COFF
`.text` size, and cycles are MAME 0.289 TMS34020 debugger
`totalcycles` from function entry to the caller's return address.
The fallback ran on the same model for this comparison.

| Code path | Bytes | Emulated cycles |
| --- | ---: | ---: |
| Previous generic expansion | 92 | 86 |
| TMS34010-compatible sequence | 32 | 34 |
| TMS34020 `RMO` | 18 | 24 |

[bit-scan]: ../../../test/MC/TMS340/bit-scan.s
[bit-scan-invalid]: ../../../test/MC/TMS340/bit-scan-invalid.s

### Register-indirect byte moves

Each word ends in `SSSS R DDDD`. Both registers belong to the file
selected by `R`. The `*` marks a register whose contents supply a bit
address. A byte may start at any bit address.

The store writes the low eight bits of `Rs`. The load sign-extends
the byte to 32 bits, updates N and Z, and clears V. The memory-to-memory
form copies eight bits between the two addresses. Stores and
memory-to-memory moves preserve the status flags.

| Form | Base word | LLVM record | TMS34010 page | TMS34020 page |
| --- | --- | --- | --- | --- |
| `MOVB Rs, *Rd` | `0x8c00` | [`MOVBrm`][td] | 12-115 | 13-154 |
| `MOVB *Rs, Rd` | `0x8e00` | [`MOVBmr`][td] | 12-118 | 13-155 |
| `MOVB *Rs, *Rd` | `0x9c00` | [`MOVBmm`][td] | 12-119 | 13-155 |

Both CPUs are covered by [byte round trips][movb-indirect] and
[operand diagnostics][movb-indirect-invalid]. [TI manuals][guides]

[movb-indirect]: ../../../test/MC/TMS340/movb-indirect.s
[movb-indirect-invalid]: ../../../test/MC/TMS340/movb-indirect-invalid.s

### Byte loads and stores with a displacement

The first word ends in `SSSS R DDDD`, as in plain indirect `MOVB`.
The second word is a signed 16-bit displacement in bit units. Both
registers share the file selected by `R`. The assembler accepts
absolute expressions in the range -32768 through 32767. The printer
uses signed decimal and retains the parentheses for a zero offset.

| Form | Base word | LLVM record | TMS34010 page | TMS34020 page |
| --- | --- | --- | --- | --- |
| `MOVB Rs, *Rd(offset)` | `0xac00` | [`MOVBrmo`][td] | 12-116 | 13-155 |
| `MOVB *Rs(offset), Rd` | `0xae00` | [`MOVBmor`][td] | 12-120 | 13-155 |

[Byte round trips][movb-offset],
[operand diagnostics][movb-offset-invalid], and
[truncation checks][movb-offset-truncated] cover both CPUs.
[TI manuals][guides]

[movb-offset]: ../../../test/MC/TMS340/movb-offset.s
[movb-offset-invalid]: ../../../test/MC/TMS340/movb-offset-invalid.s
[movb-offset-truncated]: ../../../test/MC/TMS340/movb-offset-truncated.txt

### Displaced byte copies

`MOVB *Rs(SOffset), *Rd(DOffset)` uses three words. The first ends
in `SSSS R DDDD`, and both registers belong to file `R`. The second
word is the source bit displacement and the third is the destination
bit displacement. Both are signed 16-bit absolute expressions.

The displaced form requires both parentheses. Use `(0)` for either
undisplaced address. The printer retains both offsets, and two
explicit zeros still use the three-word form.

LLVM record [`MOVBmomo`][td] uses the base word `0xbc00`. See
TMS34010 page 12-121 and TMS34020 page 13-156.

[Byte round trips][movb-copy-offset],
[operand diagnostics][movb-copy-offset-invalid], and
[truncation checks][movb-copy-offset-truncated] cover both CPUs.
[TI manuals][guides]

[movb-copy-offset]: ../../../test/MC/TMS340/movb-copy-offset.s
[movb-copy-offset-invalid]:
  ../../../test/MC/TMS340/movb-copy-offset-invalid.s
[movb-copy-offset-truncated]:
  ../../../test/MC/TMS340/movb-copy-offset-truncated.txt

### Byte loads and stores at absolute addresses

The first word ends in `R DDDD` for loads or `R SSSS` for stores.
The low 16 bits of the absolute bit address come next, followed by
the high 16 bits. The assembler accepts absolute expressions from
0 through 4294967295. The printer uses `@` and unsigned decimal.

The store writes the low eight bits of `Rs` and preserves status
flags. The load sign-extends the byte to 32 bits, updates N and Z,
and clears V. The operand tables and worked examples in the TI
manuals use a direct register for the other operand.

| Form | Base word | LLVM record | TMS34010 page | TMS34020 page |
| --- | --- | --- | --- | --- |
| `MOVB Rs, @DAddress` | `0x05e0` | [`MOVBra`][td] | 12-117 | 13-155 |
| `MOVB @SAddress, Rd` | `0x07e0` | [`MOVBar`][td] | 12-123 | 13-156 |

[Byte round trips][movb-absolute],
[operand diagnostics][movb-absolute-invalid], and
[truncation checks][movb-absolute-truncated] cover both CPUs.
[TI manuals][guides]

[movb-absolute]: ../../../test/MC/TMS340/movb-absolute.s
[movb-absolute-invalid]: ../../../test/MC/TMS340/movb-absolute-invalid.s
[movb-absolute-truncated]:
  ../../../test/MC/TMS340/movb-absolute-truncated.txt

### Byte copies between absolute addresses

`MOVB @SAddress, @DAddress` starts with the fixed opcode word
`0x0340`. The next two words hold the source bit address and the
final two hold the destination bit address. Each address is stored
low word first. Both operands accept absolute expressions from 0
through 4294967295. The copy preserves status flags.

LLVM record [`MOVBaa`][td] represents the five-word instruction
documented on TMS34010 page 12-124 and TMS34020 page 13-156.

[Byte round trips][movb-copy-absolute],
[operand diagnostics][movb-copy-absolute-invalid], and
[truncation checks][movb-copy-absolute-truncated] cover both CPUs.
[TI manuals][guides]

[movb-copy-absolute]: ../../../test/MC/TMS340/movb-copy-absolute.s
[movb-copy-absolute-invalid]:
  ../../../test/MC/TMS340/movb-copy-absolute-invalid.s
[movb-copy-absolute-truncated]:
  ../../../test/MC/TMS340/movb-copy-absolute-truncated.txt

### Plain register-indirect field moves

An indirect register holds a bit address. Both operands use the same
register file. `F` selects the field size and extension set by `SETF`.
An omitted selector defaults to 0. The printer always includes it.

Each form uses a single 16-bit word. Bit 9 holds `F`, bits 8-5 select
the source register, bit 4 selects the shared register file, and bits
3-0 select the destination register. The base words below use `F=0`.

| Form | Base word | LLVM record | TMS34010 page | TMS34020 page |
| --- | --- | --- | --- | --- |
| `MOVE Rs, *Rd [, F]` | `0x8000` | [`MOVErm`][td] | 12-127 | 13-159 |
| `MOVE *Rs, Rd [, F]` | `0x8400` | [`MOVEmr`][td] | 12-135 | 13-160 |
| `MOVE *Rs, *Rd [, F]` | `0x8800` | [`MOVEmm`][td] | 12-137 | 13-160 |

[Field move round trips][move-field-indirect] and
[operand diagnostics][move-field-indirect-invalid] cover both CPUs.
[TI manuals][guides]

[move-field-indirect]: ../../../test/MC/TMS340/move-field-indirect.s
[move-field-indirect-invalid]:
  ../../../test/MC/TMS340/move-field-indirect-invalid.s

### Register-indirect field moves with postincrement

The address register marked with `+` is incremented by the selected
field size in bits. An indirect-to-indirect copy increments both
registers. When they are the same register, the copy reads from its
original address and writes to the address after the first increment.

These forms use the same field selector and register encoding as the
plain indirect forms. Each updated address register is both a
definition and a tied input in the LLVM instruction.

| Form | Base word | LLVM record | TMS34010 page | TMS34020 page |
| --- | --- | --- | --- | --- |
| `MOVE Rs, *Rd+ [, F]` | `0x9000` | [`MOVErmp`][td] | 12-128 | 13-160 |
| `MOVE *Rs+, Rd [, F]` | `0x9400` | [`MOVEmpr`][td] | 12-139 | 13-161 |
| `MOVE *Rs+, *Rd+ [, F]` | `0x9800` | [`MOVEmpmp`][td] | 12-141 | 13-161 |

[Round trips and MC operands][move-field-postincrement] and
[operand diagnostics][move-field-postincrement-invalid] cover both CPUs.
[TI manuals][guides]

[move-field-postincrement]:
  ../../../test/MC/TMS340/move-field-postincrement.s
[move-field-postincrement-invalid]:
  ../../../test/MC/TMS340/move-field-postincrement-invalid.s

### Register-indirect field moves with predecrement

The address register marked with `-*` is decremented by the selected
field size before the access. A copy with the same address register
on both sides decrements it twice. If a load uses the same register
for the address and result, the loaded value overwrites the address.

The selector and shared register file use the plain indirect bit
layout. Each updated address register is a definition with a tied
input.

| Form | Base word | LLVM record | TMS34010 page | TMS34020 page |
| --- | --- | --- | --- | --- |
| `MOVE Rs, -*Rd [, F]` | `0xa000` | [`MOVErmd`][td] | 12-130 | 13-160 |
| `MOVE -*Rs, Rd [, F]` | `0xa400` | [`MOVEmdr`][td] | 12-143 | 13-161 |
| `MOVE -*Rs, -*Rd [, F]` | `0xa800` | [`MOVEmdmd`][td] | 12-145 | 13-161 |

[Round trips and MC operands][move-field-predecrement] and
[operand diagnostics][move-field-predecrement-invalid] cover both CPUs.
[TI manuals][guides]

[move-field-predecrement]:
  ../../../test/MC/TMS340/move-field-predecrement.s
[move-field-predecrement-invalid]:
  ../../../test/MC/TMS340/move-field-predecrement-invalid.s

### Displaced field loads and stores

A signed 16-bit displacement in bit-address units follows the opcode
word. The field selector is bit 9. The two registers share bit 4.

| Form | Base word | LLVM record | TMS34010 page | TMS34020 page |
| --- | --- | --- | --- | --- |
| `Rs, *Rd(offset)` | `0xb000` | [`MOVErmo`][td] | 12-132 | 13-160 |
| `*Rs(offset), Rd` | `0xb400` | [`MOVEmor`][td] | 12-147 | 13-162 |

[Round trips][move-field-offset], [diagnostics][move-field-offset-invalid],
and [truncation checks][move-field-offset-truncated] cover both CPUs.
[TI manuals][guides]

[move-field-offset]: ../../../test/MC/TMS340/move-field-offset.s
[move-field-offset-invalid]:
  ../../../test/MC/TMS340/move-field-offset-invalid.s
[move-field-offset-truncated]:
  ../../../test/MC/TMS340/move-field-offset-truncated.txt

### Displaced field copies

The regular copy stores the source displacement word before the
destination displacement word. The form with a postincrement
destination carries only the source displacement. It defines the
destination address register and ties its input to that definition.

| Operands | Base word | LLVM record | TMS34010 page | TMS34020 page |
| --- | --- | --- | --- | --- |
| `*Rs(S), *Rd(D)` | `0xb800` | [`MOVEmomo`][td] | 12-151 | 13-162 |
| `*Rs(S), *Rd+` | `0xd000` | [`MOVEmomp`][td] | 12-149 | 13-162 |

[Round trips and MC operands][move-field-copy-offset],
[diagnostics][move-field-copy-offset-invalid], and
[truncation checks][move-field-copy-offset-truncated] cover both CPUs.
[TI manuals][guides]

[move-field-copy-offset]: ../../../test/MC/TMS340/move-field-copy-offset.s
[move-field-copy-offset-invalid]:
  ../../../test/MC/TMS340/move-field-copy-offset-invalid.s
[move-field-copy-offset-truncated]:
  ../../../test/MC/TMS340/move-field-copy-offset-truncated.txt

### Field loads and stores at absolute addresses

The opcode word encodes the selector in bit 9 and the register in
bits 4-0. The next two words encode the unsigned 32-bit bit address,
low word first.

| Operands | Base word | LLVM record | TMS34010 page | TMS34020 page |
| --- | --- | --- | --- | --- |
| `Rs, @DAddress` | `0x0580` | [`MOVEra`][td] | 12-134 | 13-160 |
| `@SAddress, Rd` | `0x05a0` | [`MOVEar`][td] | 12-153 | 13-162 |

[Round trips][move-field-absolute],
[diagnostics][move-field-absolute-invalid],
and [truncation checks][move-field-absolute-truncated] cover both CPUs.
[TI manuals][guides]

[move-field-absolute]: ../../../test/MC/TMS340/move-field-absolute.s
[move-field-absolute-invalid]:
  ../../../test/MC/TMS340/move-field-absolute-invalid.s
[move-field-absolute-truncated]:
  ../../../test/MC/TMS340/move-field-absolute-truncated.txt

### Field copies from absolute addresses

The copy between absolute addresses encodes the 32-bit source before
the 32-bit destination, low word first for each. The postincrement
form encodes only the source address after the opcode word. It uses
the opcode register field for the tied destination address register.
Both forms encode the selector in bit 9.

| Operands | Base word | LLVM record | TMS34010 page | TMS34020 page |
| --- | --- | --- | --- | --- |
| `@SAddress, @DAddress` | `0x05c0` | [`MOVEaa`][td] | 12-157 | 13-163 |
| `@SAddress, *Rd+` | `0xd400` | [`MOVEamp`][td] | 12-155 | 13-163 |

[Round trips and MC operands][move-field-copy-absolute],
[diagnostics][move-field-copy-absolute-invalid], and
[truncation checks][move-field-copy-absolute-truncated] cover both CPUs.
[TI manuals][guides]

[move-field-copy-absolute]:
  ../../../test/MC/TMS340/move-field-copy-absolute.s
[move-field-copy-absolute-invalid]:
  ../../../test/MC/TMS340/move-field-copy-absolute-invalid.s
[move-field-copy-absolute-truncated]:
  ../../../test/MC/TMS340/move-field-copy-absolute-truncated.txt

### Symbolic absolute addresses

Absolute operands of `MOVB` and `MOVE` accept symbols with constant
bit addends.
ELF32 `REL` relocation type 1 (`R_TMS340_BIT32`) stores that signed
32-bit addend in the address words. Relocation computes `8 * S + A`,
where the symbol address `S` is measured in bytes and `A` in bits.
The result must fit an unsigned 32-bit bit address. Preserve the
referenced symbol so its byte offset is scaled at relocation time.

This is a project-local relocation under the existing ELF `EM_NONE`
machine number. Numeric addresses retain their unsigned 32-bit range.

[Relocation records and addends][movb-absolute-symbolic] and
[diagnostics][movb-absolute-symbolic-invalid] cover both CPUs.
[Field move relocations][move-field-absolute-symbolic] cover each address
position, field selection, and the postincrement destination.

[movb-absolute-symbolic]: ../../../test/MC/TMS340/movb-absolute-symbolic.s
[movb-absolute-symbolic-invalid]:
  ../../../test/MC/TMS340/movb-absolute-symbolic-invalid.s

[move-field-absolute-symbolic]:
  ../../../test/MC/TMS340/move-field-absolute-symbolic.s

### Configure and exchange field parameters

`SETF FS, FE [, F]` sets the size and extension of the selected field.
`FS` accepts 1 through 32, with 32 encoded as zero. `FE` accepts 0
for zero extension and 1 for sign extension. The instruction word
is `000001 F 101 E SSSSS`.

`EXGF Rd [, F]` exchanges the low six bits of the register with the
selected size and extension and clears its upper 26 bits. The
instruction word is `110101 F 1000 R DDDD`. LLVM ties the register
input to its definition. Both instructions default to field 0 and
print the selector explicitly.

| Mnemonic | LLVM record | TMS34010 page | TMS34020 page |
| --- | --- | --- | --- |
| `SETF` | [`SETF`][td] | 12-237 | 13-230 |
| `EXGF` | [`EXGF`][td] | 12-78 | 13-111 |

[Round trips and MC operands][field-config] and
[diagnostics][field-config-invalid] cover both CPUs. [TI manuals][guides]

[field-config]: ../../../test/MC/TMS340/field-config.s
[field-config-invalid]: ../../../test/MC/TMS340/field-config-invalid.s

### Register field extension

`SEXT Rd [, F]` fills the upper bits with the sign bit of the
selected right-justified field. `ZEXT Rd [, F]` clears those bits.
Both instructions use the selected field size, default to field 0,
and define the register tied to its input.

| Form | Base word | LLVM record | TMS34010 page | TMS34020 page |
| --- | --- | --- | --- | --- |
| `SEXT Rd [, F]` | `0x0500` | [`SEXT`][td] | 12-238 | 13-232 |
| `ZEXT Rd [, F]` | `0x0520` | [`ZEXT`][td] | 12-257 | 13-268 |

[Round trips and MC operands][field-extension] and
[diagnostics][field-extension-invalid] cover both CPUs.
[TI manuals][guides]

[field-extension]: ../../../test/MC/TMS340/field-extension.s
[field-extension-invalid]:
  ../../../test/MC/TMS340/field-extension-invalid.s

## Branches

### `JUMP Rs`

The unconditional indirect jump loads the PC from a register in
either file and clears the low four address bits. The word is
`00000001011 R SSSS`. See the Jump Indirect entry in both processor
manuals, including TMS34010 p. 12-98. [TI manuals][guides]

[Round trips][jump-register] and [diagnostics][jump-register-invalid]
cover both CPUs and LLVM record [`JUMP`][td].

[jump-register]: ../../../test/MC/TMS340/jump-register.s
[jump-register-invalid]: ../../../test/MC/TMS340/jump-register-invalid.s

### `JAcc Address`

The first word is `1100 CCCC 10000000`, followed by the 32-bit bit
address, low word first. The CPU clears the low four bits of the
address when writing the PC. The assembler retains those bits in
the encoded operand and uses `R_TMS340_BIT32` for symbolic addresses.

| Code | Canonical suffix | Other TI suffixes |
| --- | --- | --- |
| 0 | UC |  |
| 1 | P |  |
| 2 | LS | YLE |
| 3 | HI | YGT |
| 4 | LT | XLE |
| 5 | GE | XGT |
| 6 | LE |  |
| 7 | GT |  |
| 8 | LO | C, B, YN |
| 9 | HS | NC, NB, YNC, YNN |
| A | EQ | Z, YZ |
| B | NE | NZ, YNZ |
| C | V | XN |
| D | NV | XNN |
| E | N | XZ |
| F | NN | XNZ |

See the TMS34010 User's Guide pp. 12-92 and 12-93, the TMS34020
User's Guide Jump Absolute Conditional entry, and the TMS34010
Assembly Language Tools User's Guide p. 6-31. [TI manuals][guides]

[Round trips][jump-absolute], [diagnostics][jump-absolute-invalid],
[truncation checks][jump-absolute-truncated], and
[relocations][jump-absolute-symbolic] cover both CPUs.

[jump-absolute]: ../../../test/MC/TMS340/jump-absolute.s
[jump-absolute-invalid]: ../../../test/MC/TMS340/jump-absolute-invalid.s
[jump-absolute-truncated]:
  ../../../test/MC/TMS340/jump-absolute-truncated.txt
[jump-absolute-symbolic]: ../../../test/MC/TMS340/jump-absolute-symbolic.s

### `JRcc Address`

The condition suffixes match `JAcc`. Instructions with an 8-bit
displacement replace the low byte of `1100 CCCC 00000000`. The usable
short range is -127 through +127 words, excluding zero. Low bytes
`0x00` and `0x80` select the long relative and absolute formats.

The long form has a signed 16-bit displacement in its second word.
Both displacements count 16-bit words from the end of the
instruction. In printed assembly, `$` is the start of the current
instruction and the addend is in bits. The `, L` suffix preserves a
long encoding when the same target fits the short form. An automatic
jump to the next word uses the TI `NOP` substitution.

See TMS34010 pp. 12-94 through 12-97 and TMS34020 pp. 13-137 through
13-140. [TI manuals][guides]

[Round trips][jump-relative], [diagnostics][jump-relative-invalid],
and [truncation checks][jump-relative-truncated] cover both CPUs.

[jump-relative]: ../../../test/MC/TMS340/jump-relative.s
[jump-relative-invalid]: ../../../test/MC/TMS340/jump-relative-invalid.s
[jump-relative-truncated]:
  ../../../test/MC/TMS340/jump-relative-truncated.txt

### Decrement and skip jumps

All four forms tie the counter input to its definition. `DSJEQ` updates
the counter only when Z is set, and `DSJNE` only when Z is clear.
When the counter is decremented, the branch is taken if it remains
nonzero.

`DSJ`, `DSJEQ`, and `DSJNE` start at `0x0d80`, `0x0da0`, and
`0x0dc0`. They put the register in bits 4-0 and the signed word
displacement in the second word. `DSJS` starts at `0x3800` and
encodes the direction in bit 10, displacement magnitude in bits 9-5,
and register in bits 4-0. Displacements are measured from the end of
the instruction. The printed `, B` suffix retains the backward bit
when the magnitude is zero.

See TMS34010 pp. 12-70 through 12-75 and TMS34020 pp. 13-103 through
13-108. [TI manuals][guides]

[Round trips and MC operands][jump-loop], [diagnostics][jump-loop-invalid],
and [truncation checks][jump-loop-truncated] cover both CPUs.

[jump-loop]: ../../../test/MC/TMS340/jump-loop.s
[jump-loop-invalid]: ../../../test/MC/TMS340/jump-loop-invalid.s
[jump-loop-truncated]: ../../../test/MC/TMS340/jump-loop-truncated.txt

### Local relative branch targets

`JRcc` and `DSJ` forms also take a bit address or a same-section label
plus an optional bit addend. For a label, the assembler multiplies its
ELF byte offset by eight before applying the addend. The displacement
is the difference from the end of the instruction divided by 16.
Resolved branches leave no relocation in the object. Use `JAcc` for
an external or cross-section target.

[Local labels, addresses, and addends][jump-local] and
[range and section diagnostics][jump-local-invalid] cover both CPUs.
[TI manuals][guides]

[jump-local]: ../../../test/MC/TMS340/jump-local.s
[jump-local-invalid]: ../../../test/MC/TMS340/jump-local-invalid.s

### Relative jump relaxation

An unqualified `JRcc` starts with a short encoding and grows to the
long relative form as needed. A same-section target beyond the long
range uses the corresponding absolute jump and bit-address fixup.
A zero short displacement keeps the single-word `NOP` substitution.
The explicit `, L` form keeps its 16-bit displacement. Decrement
jumps keep their selected sizes. LLVM's `--mc-relax-all` uses absolute
encodings for unqualified numeric and symbolic address expressions.

[Relaxation and range boundaries][jump-relaxation] cover promotion
in both directions, a cascade across two branches, absolute fallback,
and the numeric and symbolic target forms on both CPUs.
[TI manuals][guides]

[jump-relaxation]: ../../../test/MC/TMS340/jump-relaxation.s

## Subroutines and the stack

### `CALL Rs`

The register-indirect call uses the word `00001001001 R SSSS`.
Both register files are available. It pushes the return PC, decrements
SP by 32 bits, and jumps to the word-aligned address in the source
register. Calling through SP uses its original value. LLVM record
[`CALL`][td] has implicit SP use and definition.

See the Call Subroutine - Indirect entry in both processor manuals,
including TMS34010 p. 12-48. [TI manuals][guides]

[Round trips][call-register] and [diagnostics][call-register-invalid]
cover both CPUs.

[call-register]: ../../../test/MC/TMS340/call-register.s
[call-register-invalid]: ../../../test/MC/TMS340/call-register-invalid.s

### `CALLA Address`

The opcode word `0x0d5f` is followed by the 32-bit absolute bit
address, low word first. The call pushes the return PC and jumps to
the address with its low four bits cleared. Symbolic operands emit
`R_TMS340_BIT32` at the first address word.

See the Call Subroutine - Absolute entry in both processor manuals,
including TMS34010 p. 12-49. [TI manuals][guides]

[Round trips][call-absolute], [diagnostics][call-absolute-invalid],
[truncation checks][call-absolute-truncated], and
[relocations][call-absolute-symbolic] cover both CPUs.

[call-absolute]: ../../../test/MC/TMS340/call-absolute.s
[call-absolute-invalid]: ../../../test/MC/TMS340/call-absolute-invalid.s
[call-absolute-truncated]:
  ../../../test/MC/TMS340/call-absolute-truncated.txt
[call-absolute-symbolic]: ../../../test/MC/TMS340/call-absolute-symbolic.s

### `CALLR Address`

The opcode word `0x0d3f` is followed by a signed 16-bit word
displacement from the end of the call. The call pushes the return PC
even for a zero displacement. It uses the same bit-address
calculation as the relative jumps. Local labels and bit addends are
resolved at assembly time. Use `CALLA` for an external or
cross-section target.

See TMS34010 p. 12-50 and TMS34020 p. 13-50. [TI manuals][guides]

[Round trips][call-relative], [diagnostics][call-relative-invalid],
[truncation checks][call-relative-truncated], and
[local targets][call-relative-local] cover both CPUs.

[call-relative]: ../../../test/MC/TMS340/call-relative.s
[call-relative-invalid]: ../../../test/MC/TMS340/call-relative-invalid.s
[call-relative-truncated]:
  ../../../test/MC/TMS340/call-relative-truncated.txt
[call-relative-local]: ../../../test/MC/TMS340/call-relative-local.s

### `RETS [N]`

`RETS` pops the return PC and advances SP by `32 + 16*N` bits.
The instruction word is `00001001011 NNNNN`. The cleanup count ranges
from 0 to 31 words, matching the five-bit field and the TMS34020
manual. The TMS34010 manual's prose lists 32 as the upper endpoint.
The default is zero. The printer includes the count explicitly.

See TMS34010 p. 12-232 and TMS34020 p. 13-220. [TI manuals][guides]

[Round trips][return-subroutine] and
[diagnostics][return-subroutine-invalid] cover both CPUs.

[return-subroutine]: ../../../test/MC/TMS340/return-subroutine.s
[return-subroutine-invalid]:
  ../../../test/MC/TMS340/return-subroutine-invalid.s

### `MMTM Rp, register list`

The first word is `0x0980 | Rp`, where bit 4 selects the register file.
The second word is a mask with register 0 at bit 15 and register 15
at bit 0. The instruction saves the listed registers in ascending
register order, subtracting 32 bits from Rp before each store.
LLVM ties the input pointer to its updated definition.

Named lists accept registers in any order and print in ascending
order. All listed registers use the pointer's file. A bare SP can
select either file. The manuals describe using Rp in a named list
as unpredictable, so the assembler diagnoses it. As in TI assembly,
an omitted list encodes all mask bits. An explicit numeric mask is
accepted to preserve raw encodings, including zero and masks that
name Rp.

See TMS34010 pp. 12-111 and 12-112, TMS34020 pp. 13-150 and 13-151,
and the TI Assembly Language Tools User's Guide p. 6-12.
[TI manuals][guides]

[Round trips and MC operands][store-register-list],
[diagnostics][store-register-list-invalid], and
[truncation checks][store-register-list-truncated] cover both CPUs.

[store-register-list]: ../../../test/MC/TMS340/store-register-list.s
[store-register-list-invalid]:
  ../../../test/MC/TMS340/store-register-list-invalid.s
[store-register-list-truncated]:
  ../../../test/MC/TMS340/store-register-list-truncated.txt

### `MMFM Rp, register list`

The first word is `0x09a0 | Rp`, where bit 4 selects the register file.
In the second word, bit `n` selects register `n`. The instruction loads
the highest listed register first and increments Rp by 32 bits after
each load. LLVM ties the input pointer to its updated definition.

The syntax, bank selection, and raw-mask spelling match `MMTM`. The
two instructions use opposite mask bit orders for the same named list.

See TMS34010 pp. 12-109 and 12-110 and TMS34020 pp. 13-148 and 13-149.
[TI manuals][guides]

[Round trips and MC operands][load-register-list],
[diagnostics][load-register-list-invalid], and
[truncation checks][load-register-list-truncated] cover both CPUs.

[load-register-list]: ../../../test/MC/TMS340/load-register-list.s
[load-register-list-invalid]:
  ../../../test/MC/TMS340/load-register-list-invalid.s
[load-register-list-truncated]:
  ../../../test/MC/TMS340/load-register-list-truncated.txt

### Status stack transfers

`PUSHST` (`0x01e0`) stores the status register after decrementing SP by
32 bits. `POPST` (`0x01c0`) restores the status register from the stack
and increments SP by 32 bits. Both forms have implicit SP use and
definition and have no textual operands.

See TMS34010 pp. 12-227 and 12-228 and TMS34020 pp. 13-214 and 13-215.
[TI manuals][guides]

[Round trips][status-stack] and [diagnostics][status-stack-invalid]
cover both CPUs.

[status-stack]: ../../../test/MC/TMS340/status-stack.s
[status-stack-invalid]: ../../../test/MC/TMS340/status-stack-invalid.s

## Traps, interrupts, and processor control

### `TRAP N`

The instruction word is `00001001000 NNNNN`. The operand accepts
0 through 31, including reserved vector numbers. A nonzero trap
saves the return PC and status on the stack, updates status, and
loads the selected vector.
Trap zero loads the reset vector without saving PC or status.
LLVM uses a separate record for level zero to model its stack
effects. Both records print `TRAP N`.

See TMS34010 pp. 12-253 to 12-254 and TMS34020 pp. 13-253 to
13-255. [TI manuals][guides]

[All selectors and MC operands][software-trap] and
[diagnostics][software-trap-invalid] cover both CPUs.

[software-trap]: ../../../test/MC/TMS340/software-trap.s
[software-trap-invalid]: ../../../test/MC/TMS340/software-trap-invalid.s

### `TRAPL N`

TMS34020 encodes the long trap with opcode word `0x080f`
followed by a signed 16-bit selector. All selectors, including
zero, save the return PC and status on the stack before loading
the vector. A few vector numbers are reserved by TI.

[Round trips and CPU gating][software-trap-long],
[selector diagnostics][software-trap-long-invalid], and
[truncation checks][software-trap-long-truncated] cover this form.
See TMS34020 pp. 13-256 to 13-257. [TI manuals][guides]

[software-trap-long]: ../../../test/MC/TMS340/software-trap-long.s
[software-trap-long-invalid]:
  ../../../test/MC/TMS340/software-trap-long-invalid.s
[software-trap-long-truncated]:
  ../../../test/MC/TMS340/software-trap-long-truncated.txt

### Interrupt-enable and carry controls

Each mnemonic has no operands and uses an exact 16-bit word.
`DINT` and `EINT` change the global interrupt enable. `CLRC` and
`SETC` change carry. The remaining status bits are unaffected.

| Mnemonic | Word | Effect | TMS34010 page |
| --- | --- | --- | --- |
| [`CLRC`][td] | `0x0320` | Clear carry | 12-52 |
| [`DINT`][td] | `0x0360` | Disable maskable interrupts | 12-62 |
| [`EINT`][td] | `0x0d60` | Enable maskable interrupts | 12-76 |
| [`SETC`][td] | `0x0de0` | Set carry | 12-236 |

See the corresponding entries in the TMS34020 User's Guide.
[TI manuals][guides]

[Round trips][status-bit-control],
[diagnostics][status-bit-control-invalid],
and [reserved encodings][status-bit-control-reserved] cover both CPUs.

[status-bit-control]: ../../../test/MC/TMS340/status-bit-control.s
[status-bit-control-invalid]:
  ../../../test/MC/TMS340/status-bit-control-invalid.s
[status-bit-control-reserved]:
  ../../../test/MC/TMS340/status-bit-control-reserved.txt

### Status register transfers

`GETST Rd` copies status into the destination register. `PUTST Rs`
copies the source register into status. Both forms accept a general
register in either file. The low five bits encode that register,
including its file selector.

| Form | Base word | TMS34010 page | TMS34020 page |
| --- | --- | --- | --- |
| [`GETST Rd`][td] | `0x0180` | 12-90 | 13-132 |
| [`PUTST Rs`][td] | `0x01a0` | 12-229 | 13-216 |

[Round trips and MC operands][status-register-transfer] and
[diagnostics][status-register-transfer-invalid] cover both CPUs.
[TI manuals][guides]

[status-register-transfer]:
  ../../../test/MC/TMS340/status-register-transfer.s
[status-register-transfer-invalid]:
  ../../../test/MC/TMS340/status-register-transfer-invalid.s

### Program counter and revision register forms

`GETPC Rd` reads the bit address of the next instruction. `EXGPC Rd`
exchanges that address with the value in Rd and jumps to the
word-aligned target. LLVM ties its register input to its definition.
`REV Rd` writes the processor revision information into Rd. Each
form uses the low five bits for the register and file.

| Form | Base word | TMS34010 page | TMS34020 page |
| --- | --- | --- | --- |
| [`GETPC Rd`][td] | `0x0140` | 12-89 | 13-130 |
| [`EXGPC Rd`][td] | `0x0120` | 12-79 | 13-112 |
| [`REV Rd`][td] | `0x0020` | 12-233 | 13-221 |

[Round trips and MC operands][processor-register] and
[diagnostics][processor-register-invalid] cover both CPUs.
[TI manuals][guides]

[processor-register]: ../../../test/MC/TMS340/processor-register.s
[processor-register-invalid]:
  ../../../test/MC/TMS340/processor-register-invalid.s

### Interrupt and monitor returns

`RETI` and `RETM` take no operands. They pop the saved
status and program counter from the stack. These use 64 bits. On
TMS34020, `RETI` also restores extra state indicated by the saved
IX or SF bit.

| Form | Word | TMS34010 page | TMS34020 page |
| --- | --- | --- | --- |
| [`RETI`][td] | `0x0940` | 12-230 | 13-217 |
| [`RETM`][td] | `0x0860` | - | 13-219 |

[Interrupt return tests][interrupt-return] cover both CPUs.
[Monitor return tests][monitor-return] cover TMS34020 and reject
the instruction on TMS34010. [TI manuals][guides]

[interrupt-return]: ../../../test/MC/TMS340/interrupt-return.s
[monitor-return]: ../../../test/MC/TMS340/monitor-return.s

### Emulation and processor control instructions

TMS34010 encodes operandless `EMU` as `0x0100`. TMS34020 requires
`EMU count`, with an unsigned count in bits 4-0, so the same word
prints `EMU 0` on that CPU. TMS34020 also defines operandless
`IDLE` (`0x0040`), which waits for an enabled interrupt.

| Form | Base word | TMS34010 page | TMS34020 page |
| --- | --- | --- | --- |
| [`EMU`][td] | `0x0100` | 12-77 | - |
| [`EMU count`][td] | `0x0100` | - | 13-110 |
| [`IDLE`][td] | `0x0040` | - | 13-133 |

[TMS34010 tests][emulation-34010] and
[TMS34020 tests][emulation-34020] cover round trips and diagnostics.
[TI manuals][guides]

[emulation-34010]: ../../../test/MC/TMS340/emulation-34010.s
[emulation-34020]: ../../../test/MC/TMS340/emulation-34020.s

## Coordinate and graphics-address instructions

### Register half transfers

`MOVX Rs, Rd` replaces bits 15-0 of Rd and `MOVY Rs, Rd` replaces
bits 31-16. Each preserves the other half and the status flags. The
destination register is tied to its input. Both operands share the
register file bit.

| Form | Base word | TMS34010 page | TMS34020 page |
| --- | --- | --- | --- |
| [`MOVX Rs, Rd`][td] | `0xec00` | 12-162 | 13-170 |
| [`MOVY Rs, Rd`][td] | `0xee00` | 12-163 | 13-171 |

[Round trips and MC operands][coordinate-half] and
[operand diagnostics][coordinate-half-invalid] cover both CPUs.
[TI manuals][guides]

[coordinate-half]: ../../../test/MC/TMS340/coordinate-half.s
[coordinate-half-invalid]:
  ../../../test/MC/TMS340/coordinate-half-invalid.s

### Register coordinate arithmetic

`ADDXY` and `SUBXY` operate on each 16-bit half independently.
The destination register is tied to its input. `CMPXY` reads both
registers and updates the coordinate condition flags. All three
forms require the explicit registers to share a file.

| Form | Base word | TMS34010 page | TMS34020 page |
| --- | --- | --- | --- |
| [`ADDXY Rs, Rd`][td] | `0xe000` | 12-41 | 13-38 |
| [`SUBXY Rs, Rd`][td] | `0xe200` | 12-252 | 13-246 |
| [`CMPXY Rs, Rd`][td] | `0xe400` | 12-56 | 13-84 |

[Round trips and MC operands][coordinate-arithmetic] and
[operand diagnostics][coordinate-arithmetic-invalid] cover both CPUs.
[TI manuals][guides]

[coordinate-arithmetic]: ../../../test/MC/TMS340/coordinate-arithmetic.s
[coordinate-arithmetic-invalid]:
  ../../../test/MC/TMS340/coordinate-arithmetic-invalid.s

### Immediate coordinate addition

[`ADDXYI IL, Rd`][td] is TMS34020-only. The opcode word `0x0c00`
includes Rd in bits 4-0. The next words carry the X half and then
the Y half of the immediate. Each is added independently to the
corresponding half of Rd. The destination is tied to its input.

[Round trips and CPU gating][coordinate-add-immediate],
[operand diagnostics][coordinate-add-immediate-invalid], and
[truncation checks][coordinate-add-immediate-truncated] cover this form.
See TMS34020 p. 13-39. [TI manuals][guides]

[coordinate-add-immediate]:
  ../../../test/MC/TMS340/coordinate-add-immediate.s
[coordinate-add-immediate-invalid]:
  ../../../test/MC/TMS340/coordinate-add-immediate-invalid.s
[coordinate-add-immediate-truncated]:
  ../../../test/MC/TMS340/coordinate-add-immediate-truncated.txt

### Point-to-window comparison

`CPW Rs, Rd` compares Rs against the inclusive corners in B5
(WSTART) and B6 (WEND). It writes the outcode to bits 8-5 of Rd,
clears the other result bits, and sets V for an outside point.
The explicit operands share a file. The window registers are
always in the B file.

| Form | Base word | TMS34010 page | TMS34020 page |
| --- | --- | --- | --- |
| [`CPW Rs, Rd`][td] | `0xe600` | 12-57 | 13-85 |

[Round trips and MC operands][coordinate-window] and
[operand diagnostics][coordinate-window-invalid] cover both CPUs.
[TI manuals][guides]

[coordinate-window]: ../../../test/MC/TMS340/coordinate-window.s
[coordinate-window-invalid]:
  ../../../test/MC/TMS340/coordinate-window-invalid.s

### Array clipping

[`CLIP`][td] is a TMS34020 instruction with no explicit operands.
The input array uses B2 (DADDR) and B7 (DYDX); the window uses B5
(WSTART) and B6 (WEND). The instruction updates B2 and B7 when the
array needs clipping and intersects the window. It also updates
Z and V. The instruction word is `0x08f2`.

[Round trips and diagnostics][coordinate-clip] cover the TMS34020
form and TMS34010 rejection. See TMS34020 p. 13-55.
[TI manuals][guides]

[coordinate-clip]: ../../../test/MC/TMS340/coordinate-clip.s

### Destination coordinate conversions

`CVXYL Rs, Rd` converts the packed coordinate in Rs to a linear bit
address in Rd using the destination pitch and the origin in B4.
The two explicit registers share a file. TMS34020 `CVDXYL Rd`
converts Rd in place and takes the origin from A4 or B4, matching
the file of Rd. CVDXYL ties its destination to its input and
conservatively records both possible offset registers as uses.

Both forms read CONVDP and PSIZE. The instruction metadata also
records the destination pitch register B3.

| Form | Base word | TMS34010 page | TMS34020 page |
| --- | --- | --- | --- |
| [`CVXYL Rs, Rd`][td] | `0xe800` | 12-59 | 13-92 |
| [`CVDXYL Rd`][td] | `0x0a80` | - | 13-87 |

[CVXYL round trips][coordinate-convert] and
[operand diagnostics][coordinate-convert-invalid] cover both CPUs.
[CVDXYL round trips][coordinate-convert-destination] and
[operand diagnostics][coordinate-convert-destination-invalid] cover
TMS34020 and CPU gating. [TI manuals][guides]

[coordinate-convert]: ../../../test/MC/TMS340/coordinate-convert.s
[coordinate-convert-invalid]:
  ../../../test/MC/TMS340/coordinate-convert-invalid.s
[coordinate-convert-destination]:
  ../../../test/MC/TMS340/coordinate-convert-destination.s
[coordinate-convert-destination-invalid]:
  ../../../test/MC/TMS340/coordinate-convert-destination-invalid.s

### Source and mask coordinate conversions

TMS34020 `CVSXYL Rs, Rd` converts the coordinate in Rd in place
using source pitch (SPTCH in B1 and CONVSP) and pixel size. Rs
supplies the linear offset and shares the destination register
file. `CVMXYL Rd` uses the mask pitch (MPTCH in B11 and CONVMP).
It uses a one-bit pixel size and omits the offset. Both tie Rd
to its input and preserve the status flags.

| Form | Base word | TMS34020 page |
| --- | --- | --- |
| [`CVSXYL Rs, Rd`][td] | `0xea00` | 13-91 |
| [`CVMXYL Rd`][td] | `0x0a60` | 13-89 |

[Round trips and CPU gating][coordinate-convert-source-mask] and
[operand diagnostics][coordinate-convert-source-mask-invalid]
cover both forms. [TI manuals][guides]

[coordinate-convert-source-mask]:
  ../../../test/MC/TMS340/coordinate-convert-source-mask.s
[coordinate-convert-source-mask-invalid]:
  ../../../test/MC/TMS340/coordinate-convert-source-mask-invalid.s

### Pitch conversion setup

These TMS34020 instructions take no operands. Each reads an
implicit B-file pitch register and writes the corresponding I/O
conversion factor. TI specifies an `MWAIT` before using the
updated factor.

| Form | Word | Pitch input | Conversion factor | TMS34020 page |
| --- | --- | --- | --- | --- |
| [`SETCDP`][td] | `0x0273` | B3 (DPTCH) | CONVDP | 13-227 |
| [`SETCSP`][td] | `0x0251` | B1 (SPTCH) | CONVSP | 13-229 |
| [`SETCMP`][td] | `0x02fb` | B11 (MPTCH) | CONVMP | 13-228 |

[Round trips and diagnostics][coordinate-pitch] cover all three
forms and CPU gating. [TI manuals][guides]

[coordinate-pitch]: ../../../test/MC/TMS340/coordinate-pitch.s

## Pixel transfers and operations

### Linear pixel stores

[`PIXT Rs, *Rd`][td] takes a pixel from Rs and writes it to the
linear bit address in Rd. PSIZE selects the low bits of Rs.
The transfer can apply pixel processing, transparency, and
plane masking. Both explicit registers share the file bit.

| Form | Base word | TMS34010 page | TMS34020 page |
| --- | --- | --- | --- |
| `PIXT Rs, *Rd` | `0xf800` | 12-213 | 13-207 |

[Round trips and MC operands][pixel-linear-store] and
[operand diagnostics][pixel-linear-store-invalid] cover both CPUs.
[TI manuals][guides]

[pixel-linear-store]: ../../../test/MC/TMS340/pixel-linear-store.s
[pixel-linear-store-invalid]:
  ../../../test/MC/TMS340/pixel-linear-store-invalid.s

### Linear pixel loads and copies

`PIXT *Rs, Rd` loads a pixel from the linear bit address in Rs,
right-justified and zero-extended into Rd. `PIXT *Rs, *Rd`
transfers a pixel between linear addresses using the configured
pixel processing, transparency, and plane mask. Both forms
use PSIZE and require the explicit registers to share a file.

| Form | Base word | TMS34010 page | TMS34020 page |
| --- | --- | --- | --- |
| [`PIXT *Rs, Rd`][td] | `0xfa00` | 12-218 | 13-208 |
| [`PIXT *Rs, *Rd`][td] | `0xfc00` | 12-220 | 13-209 |

[Round trips and MC operands][pixel-linear-load-copy] and
[operand diagnostics][pixel-linear-load-copy-invalid] cover both CPUs.
[TI manuals][guides]

[pixel-linear-load-copy]:
  ../../../test/MC/TMS340/pixel-linear-load-copy.s
[pixel-linear-load-copy-invalid]:
  ../../../test/MC/TMS340/pixel-linear-load-copy-invalid.s

### XY pixel stores

[`PIXT Rs, *Rd.XY`][td] takes the low PSIZE bits from Rs and writes
the pixel at the coordinate in Rd. The conversion uses B3
(DPTCH) and B4 (OFFSET). When window checking is enabled,
B5 (WSTART) and B6 (WEND) provide the window corners. Both
explicit registers share the file bit.

| Form | Base word | TMS34010 page | TMS34020 page |
| --- | --- | --- | --- |
| `PIXT Rs, *Rd.XY` | `0xf000` | 12-215 | 13-208 |

[Round trips and MC operands][pixel-xy-store] and
[operand diagnostics][pixel-xy-store-invalid] cover both CPUs.
[TI manuals][guides]

[pixel-xy-store]: ../../../test/MC/TMS340/pixel-xy-store.s
[pixel-xy-store-invalid]: ../../../test/MC/TMS340/pixel-xy-store-invalid.s

### XY pixel loads and copies

`PIXT *Rs.XY, Rd` reads a pixel at the coordinate in Rs and zero
extends it into Rd. The source conversion uses B1 (SPTCH) and B4
(OFFSET). `PIXT *Rs.XY, *Rd.XY` also uses B3 for the destination
pitch and B5/B6 for window checking. The two explicit registers
share a file. Mixed linear and XY indirect operands have no
PIXT encoding.

| Form | Base word | TMS34010 page | TMS34020 page |
| --- | --- | --- | --- |
| [`PIXT *Rs.XY, Rd`][td] | `0xf200` | 12-222 | 13-209 |
| [`PIXT *Rs.XY, *Rd.XY`][td] | `0xf400` | 12-224 | 13-209 |

[Round trips and MC operands][pixel-xy-load-copy] and
[operand diagnostics][pixel-xy-load-copy-invalid] cover both CPUs.
[TI manuals][guides]

[pixel-xy-load-copy]: ../../../test/MC/TMS340/pixel-xy-load-copy.s
[pixel-xy-load-copy-invalid]:
  ../../../test/MC/TMS340/pixel-xy-load-copy-invalid.s

### Pixel size and replication

TMS34020 `GETPS Rd` reads PSIZE. `EXGPS Rd` exchanges Rd with
PSIZE, writing the low 16 bits of the old Rd to PSIZE. `RPIX Rd`
replicates the low PSIZE bits throughout Rd. EXGPS and RPIX read
and define the same general register.

| Form | Base word | TMS34020 page |
| --- | --- | --- |
| [`GETPS Rd`][td] | `0x02c0` | 13-131 |
| [`EXGPS Rd`][td] | `0x02a0` | 13-113 |
| [`RPIX Rd`][td] | `0x0280` | 13-225 |

[Round trips and CPU gating][pixel-size] and
[operand diagnostics][pixel-size-invalid] cover the three forms.
[TI manuals][guides]

[pixel-size]: ../../../test/MC/TMS340/pixel-size.s
[pixel-size-invalid]: ../../../test/MC/TMS340/pixel-size-invalid.s

### Pixel searches

`FPIXEQ` and `FPIXNE` are TMS34020 instructions with no explicit
operands. They scan from B10 (MADDR) for a pixel equal to or
different from B8 (COLOR0), respectively. B11 (MPTCH) holds the
signed count. Its sign selects the search direction. The search
updates B10 and B11 and sets Z when it finds a qualifying pixel.

| Form | Word | TMS34020 page |
| --- | --- | --- |
| [`FPIXEQ`][td] | `0x0abb` | 13-126 |
| [`FPIXNE`][td] | `0x0adb` | 13-128 |

[Round trips, CPU gating, and operand diagnostics][pixel-search]
cover both forms. [TI manuals][guides]

[pixel-search]: ../../../test/MC/TMS340/pixel-search.s

## Block graphics and drawing

### Draw and advance

[`DRAV Rs, Rd`][td] draws a pixel from B9 (COLOR1) at the XY
coordinate in Rd. It adds the signed X and Y increments in Rs
to the corresponding halves of Rd independently. Rd is tied
to its input and both explicit registers share a file.
B3/B4 supply the pitch and origin, and B5/B6 supply the window.

| Form | Base word | TMS34010 page | TMS34020 page |
| --- | --- | --- | --- |
| `DRAV Rs, Rd` | `0xf600` | 12-67 | 13-100 |

[Round trips and MC operands][draw-advance] and
[operand diagnostics][draw-advance-invalid] cover both CPUs.
[TI manuals][guides]

[draw-advance]: ../../../test/MC/TMS340/draw-advance.s
[draw-advance-invalid]: ../../../test/MC/TMS340/draw-advance-invalid.s

### Array fills

`FILL L` and `FILL XY` fill the array described by B2 (DADDR),
B3 (DPTCH), and B7 (DYDX) using B9 (COLOR1). The mode is a
literal keyword. XY addressing adds the origin and window
registers B4-B6. The XY form can update B7 during window
checking. Both records include the scratch registers clobbered
on TMS34010.

| Form | Word | TMS34010 page | TMS34020 page |
| --- | --- | --- | --- |
| [`FILL L`][td] | `0x0fc0` | 12-80 | 13-114 |
| [`FILL XY`][td] | `0x0fe0` | 12-84 | 13-117 |

[Round trips][block-fill] and [operand diagnostics][block-fill-invalid]
cover both CPUs. [TI manuals][guides]

[block-fill]: ../../../test/MC/TMS340/block-fill.s
[block-fill-invalid]: ../../../test/MC/TMS340/block-fill-invalid.s

### Linear-source pixel block transfers

`PIXBLT L, L` and `PIXBLT L, XY` read the source array at the
linear address in B0. B1 and B3 supply the array pitches, B2
supplies the destination, and B7 supplies the array dimensions.
The destination mode is a literal keyword. With an XY destination,
B4-B6 supply the origin and window. The shared records allow for
the B10-B14 scratch registers clobbered by TMS34010.

| Form | Word | TMS34010 page | TMS34020 page |
| --- | --- | --- | --- |
| [`PIXBLT L, L`][td] | `0x0f00` | 12-187 | 13-194 |
| [`PIXBLT L, XY`][td] | `0x0f20` | 12-193 | 13-194 |

[Round trips][pixel-block-linear] and
[operand diagnostics][pixel-block-linear-invalid] cover both CPUs.
[TI manuals][guides]

[pixel-block-linear]: ../../../test/MC/TMS340/pixel-block-linear.s
[pixel-block-linear-invalid]:
  ../../../test/MC/TMS340/pixel-block-linear-invalid.s

### XY-source pixel block transfers

`PIXBLT XY, L` and `PIXBLT XY, XY` read the source array at the
coordinate in B0. B1 supplies the source pitch; B4 supplies the
origin for XY addressing. The XY destination also uses the
window registers B5 and B6. Both forms update the source and
destination addresses during the transfer.

| Form | Word | TMS34010 page | TMS34020 page |
| --- | --- | --- | --- |
| [`PIXBLT XY, L`][td] | `0x0f40` | 12-200 | 13-195 |
| [`PIXBLT XY, XY`][td] | `0x0f60` | 12-206 | 13-196 |

[Round trips][pixel-block-xy] and
[operand diagnostics][pixel-block-xy-invalid] cover both CPUs.
[TI manuals][guides]

[pixel-block-xy]: ../../../test/MC/TMS340/pixel-block-xy.s
[pixel-block-xy-invalid]: ../../../test/MC/TMS340/pixel-block-xy-invalid.s

### Binary-source pixel block transfers

`PIXBLT B, L` and `PIXBLT B, XY` expand a one-bit source array
at the linear address in B0. B8 (COLOR0) and B9 (COLOR1) provide
the colors for zero and one bits. The output array is addressed
linearly or by XY coordinates according to the second keyword.

| Form | Word | TMS34010 page | TMS34020 page |
| --- | --- | --- | --- |
| [`PIXBLT B, L`][td] | `0x0f80` | 12-174 | 13-192 |
| [`PIXBLT B, XY`][td] | `0x0fa0` | 12-179 | 13-193 |

[Round trips][pixel-block-binary] and
[operand diagnostics][pixel-block-binary-invalid] cover both CPUs.
[TI manuals][guides]

[pixel-block-binary]: ../../../test/MC/TMS340/pixel-block-binary.s
[pixel-block-binary-invalid]:
  ../../../test/MC/TMS340/pixel-block-binary-invalid.s

### Line drawing

`LINE` uses an XY start at B2 (DADDR) and supports window
checking. TMS34020 `FLINE` takes a linear start and skips the
window checks. Both update the decision variable, pointer,
and count. Bit 7 selects the algorithm for a zero decision
variable. An omitted `LINE` selector defaults to zero. The
printer emits the selector for both mnemonics.

| Form | Base word | TMS34010 page | TMS34020 page |
| --- | --- | --- | --- |
| [`LINE [0 or 1]`][td] | `0xdf1a` | 12-99 | 13-142 |
| [`FLINE 0 or 1`][td] | `0xde1a` | - | 13-121 |

[LINE round trips][draw-line] and [diagnostics][draw-line-invalid]
cover both CPUs. [FLINE round trips and CPU gating][draw-fast-line]
and [diagnostics][draw-fast-line-invalid] cover TMS34020.
The TI assembler guide lists the `LINE` default on p. 6-26.
[TI manuals][guides]

[draw-line]: ../../../test/MC/TMS340/draw-line.s
[draw-line-invalid]: ../../../test/MC/TMS340/draw-line-invalid.s
[draw-fast-line]: ../../../test/MC/TMS340/draw-fast-line.s
[draw-fast-line-invalid]: ../../../test/MC/TMS340/draw-fast-line-invalid.s

### Line initialization

[`LINIT`][td] prepares the implied operands for TMS34020 line
drawing from the XY endpoints in B2 and B7. B5 and B6 supply
the window. It writes the decision variable to B0, dimensions
to B7, count to B10, and increments to B11 and B12. Its fixed
word is `0x0c57`.

[Round trips and diagnostics][draw-line-init] cover the form and
CPU gating. See TMS34020 p. 13-146. [TI manuals][guides]

[draw-line-init]: ../../../test/MC/TMS340/draw-line-init.s

### Pattern and trapezoidal fills

TMS34020 `PFILL XY` expands B13 (PATTERN) using B8 and B9 for
the two colors. B14 supplies the pattern offset. `TFILL XY`
fills one horizontal span and advances the fixed-point X
endpoints and the Y position. The assembler also accepts bare
`TFILL`, as in TI's example on p. 13-252.

| Form | Word | TMS34020 page |
| --- | --- | --- |
| [`PFILL XY`][td] | `0x0a37` | 13-184 |
| [`TFILL XY`][td] | `0x0efa` | 13-249 |

[Round trips and CPU gating][block-special-fill] and
[operand diagnostics][block-special-fill-invalid] cover both forms.
[TI manuals][guides]

[block-special-fill]: ../../../test/MC/TMS340/block-special-fill.s
[block-special-fill-invalid]:
  ../../../test/MC/TMS340/block-special-fill-invalid.s

### Masked pixel block transfers

[`PIXBLT L, M, L`][td] transfers between linear arrays on TMS34020.
B10 (MADDR) and B11 (MPTCH) describe a binary mask array.
A corresponding set mask bit permits each destination write.
The fixed instruction word is `0x0e17`.

[Round trips and CPU gating][pixel-block-masked] and
[operand diagnostics][pixel-block-masked-invalid] cover this form.
See TMS34020 p. 13-204. [TI manuals][guides]

[pixel-block-masked]: ../../../test/MC/TMS340/pixel-block-masked.s
[pixel-block-masked-invalid]:
  ../../../test/MC/TMS340/pixel-block-masked-invalid.s

### Bit block moves

[`BLMOVE S, D`][td] copies consecutive bits on TMS34020. B0 and
B2 hold the source and destination addresses and B7 holds the
bit count. The flags are independently zero or one. A zero
requires 32-bit alignment for that address, and a one permits
any bit alignment. The base word is `0x00f0`, with S in bit 1
and D in bit 0. The instruction advances both addresses and
decrements B7.

[All flag combinations and CPU gating][block-move] and
[operand diagnostics][block-move-invalid] cover this form.
See TMS34020 pp. 13-44 to 13-45. [TI manuals][guides]

[block-move]: ../../../test/MC/TMS340/block-move.s
[block-move-invalid]: ../../../test/MC/TMS340/block-move-invalid.s

### VRAM block graphics

TMS34020 `VLCOL` loads the external VRAM color latches from B9
(COLOR1). `VFILL L` fills a linear destination from those
latches. `VBLT B, L` uses a binary source as a write mask for
the linear destination. The block forms use dimensions in B7
and require VRAM block-write hardware. The destination pitch
in B3 must be a multiple of 128 bits. Supported pixel sizes
are 4, 8, 16, and 32 bits.

| Form | Word | TMS34020 page |
| --- | --- | --- |
| [`VBLT B, L`][td] | `0x0857` | 13-259 |
| [`VFILL L`][td] | `0x0a57` | 13-262 |
| [`VLCOL`][td] | `0x0a00` | 13-264 |

[Round trips and CPU gating][vram-block] and
[operand diagnostics][vram-block-invalid] cover all three forms.
[TI manuals][guides]

[vram-block]: ../../../test/MC/TMS340/vram-block.s
[vram-block-invalid]: ../../../test/MC/TMS340/vram-block-invalid.s

## TMS34020 scalar and system extensions

### Compact constant comparison

[`CMPK K, Rd`][td] subtracts K from Rd for the condition flags
and preserves Rd. K accepts 1 through 32. The five-bit field
in bits 9-5 encodes 32 as zero. Bits 4-0 encode Rd. The base
word is `0x3400`.

[Round trips and CPU gating][compact-compare] and
[operand diagnostics][compact-compare-invalid] cover this form.
See TMS34020 p. 13-83. [TI manuals][guides]

[compact-compare]: ../../../test/MC/TMS340/compact-compare.s
[compact-compare-invalid]:
  ../../../test/MC/TMS340/compact-compare-invalid.s

### Memory wait

[`MWAIT`][td] waits for a pending memory write to finish before
execution continues. It takes no operands and has exact opcode
word `0x0080`. A typical use is between a pitch setup instruction
and a graphics instruction that consumes the new I/O value.

[Round trips and diagnostics][memory-wait] cover this form and
TMS34010 rejection. See TMS34020 p. 13-177. [TI manuals][guides]

[memory-wait]: ../../../test/MC/TMS340/memory-wait.s

### Atomic field exchange

[`SWAPF *Rs, Rd, 0`][td] atomically exchanges Rd with the memory
field at the bit address in Rs. It uses the size and extension of
field 0. The operands share a register file, and Rd is tied to
its input. The assembler accepts an omitted selector as shown in
TI's examples. The printer emits the fixed selector explicitly.

The opcode base is `0x7e00`. Hardware requires the field to fit
within a 32-bit word. In 16-bit memory only bits in the first word
are exchanged.

[Round trips and CPU gating][swap-field] and
[operand diagnostics][swap-field-invalid] cover this form.
See TMS34020 pp. 13-247 to 13-248. [TI manuals][guides]

[swap-field]: ../../../test/MC/TMS340/swap-field.s
[swap-field-invalid]: ../../../test/MC/TMS340/swap-field-invalid.s

## TMS34020 coprocessor instructions

Coprocessor commands carry a 21-bit command and a three-bit ID.
The `.coproc ID` directive changes the ID used when an instruction
omits it. The initial ID is zero. The printer includes the ID so
disassembly can be assembled independently of directive state.

### Internal coprocessor execution

[`CEXEC size, command [, ID] [, L]`][td] uses size 0 for 32-bit
values and size 1 for 64-bit values. When command bits 6 and 7
are clear, the short encoding starts at `0xd800` and takes two
words. Other commands take three words starting with `0x0600`.
The `L` suffix forces the long encoding and the printer retains
it on long instructions.

[Round trips and CPU gating][coprocessor-exec],
[operand diagnostics][coprocessor-exec-invalid], and
[truncation tests][coprocessor-exec-truncated] cover both encodings.
See TMS34020 pp. 10-5 and 13-51 to 13-54. [TI manuals][guides]

`ADDF CRs1, CRs2, CRd` and `ADDD CRs1, CRs2, CRd` select the short
`CEXEC` encoding with the current `.coproc` ID. `ADDD` sets the size
bit for double precision. An ordinary source register from each of the
RA and RB banks can appear in either order. C or CT can supply either
source, and the two different feedback registers cannot be paired as
sources. The disassembler prints the equivalent raw `CEXEC`. See the
TMS34082 handbook, p. 7-24. [ADDF tests][fpu-addf] [ADDD tests][fpu-addd]

The five-operand form `ADDF Rs1, Rs2, CRs1, CRs2, CRd` loads two
host registers into opposite FPU banks, preserving the supplied
host-to-FPU register pairing, and adds the loaded values. It uses
the two-register `CMOVGC` command. See the TMS34082 handbook,
p. 7-25. [Load-and-add tests][fpu-load-add]

[fpu-load-add]: ../../../test/MC/TMS340/fpu-load-add.s

Register-only `SUBF`, `MPYF`, and `DIVF` and their double-precision
forms `SUBD`, `MPYD`, and `DIVD` use the same short `CEXEC` register
fields. Multiply accepts the two banks in either order. Subtract
selects a direction bit when the minuend occupies the RB field.
Divide requires the dividend in the RA field and the divisor in the
RB field. See the TMS34082 handbook, pp. 7-89, 7-139, and 7-171 to
7-172. [Single precision tests][fpu-arithmetic-f]
[Double precision tests][fpu-arithmetic-d]

[fpu-arithmetic-f]: ../../../test/MC/TMS340/fpu-arithmetic-f.s
[fpu-arithmetic-d]: ../../../test/MC/TMS340/fpu-arithmetic-d.s

Register-only `CMPF CRs1, CRs2` and `CMPD CRs1, CRs2` set FPU status
from the difference of the two operands. They require the RA source
before the RB source. `GETCST` copies the four condition flags into
the host status register through `CMOVCS`. Both use the current
`.coproc` ID. See the TMS34082 handbook, pp. 7-57 and 7-93.
[Compare tests][fpu-compare]

[fpu-compare]: ../../../test/MC/TMS340/fpu-compare.s

Register-only `CVFD`, `CVDF`, `CVFI`, `CVDI`, `CVIF`, and `CVID`
convert between IEEE binary32, IEEE binary64, and signed 32-bit
integers. Each uses an RA source, a destination in either register
bank, and the current `.coproc` ID. Conversion from integer excludes
the C and CT feedback registers. See the TMS34082 handbook,
pp. 7-65 to 7-83. [Conversion tests][fpu-convert]

[fpu-convert]: ../../../test/MC/TMS340/fpu-convert.s

The register forms `MOVF Rs, CRd` and `MOVF CRs, Rd` transfer one
32-bit word between a TMS34020 register and a TMS34082 data or control
register. They use the current `.coproc` ID and disassemble as the
one-register `CMOVGC` and `CMOVCG` forms, respectively. See the TMS34082
handbook, Table 4-3 and pp. 7-118 and 7-120. [Move tests][fpu-movf]

The register forms `MOVD Rs1, Rs2, CRd` and `MOVD CRs, Rd1, Rd2`
transfer one 64-bit value using two host registers in assembly operand
order. The TMS34082 configuration register's LOAD bit determines which
word moves first. The default is the most significant word first.
The disassembler prints the two-register raw forms. See the TMS34082
handbook, pp. 7-119 and 7-121. [Double move tests][fpu-movd]

The memory forms of `MOVF` load with `CMOVMC` or store with `CMOVCM`.
Use `*Rn+` for postincrement or `-*Rn` for predecrement. A constant
count from 1 to 32 selects the number of 32-bit words and defaults to
one. Postincrement loads also accept a host register holding the
32-bit transfer count. See the TMS34082 handbook, pp. 7-122 to 7-131.
[Memory move tests][fpu-movf-memory]

The memory forms of `MOVD` use the same addressing modes and accept
constant counts from 1 to 16 double-precision values. The transfer
field encodes two 32-bit words per value. A host count register on a
postincrement load holds the number of 32-bit words. It must hold an
even value in the range 0 to 30, where zero encodes 32 words.
[Memory double move tests][fpu-movd-memory]

[fpu-movd-memory]: ../../../test/MC/TMS340/fpu-movd-memory.s
[fpu-movf-memory]: ../../../test/MC/TMS340/fpu-movf-memory.s
[fpu-movd]: ../../../test/MC/TMS340/fpu-movd.s
[fpu-addd]: ../../../test/MC/TMS340/fpu-addd.s
[fpu-addf]: ../../../test/MC/TMS340/fpu-addf.s
[fpu-movf]: ../../../test/MC/TMS340/fpu-movf.s

[coprocessor-exec]: ../../../test/MC/TMS340/coprocessor-exec.s
[coprocessor-exec-invalid]:
  ../../../test/MC/TMS340/coprocessor-exec-invalid.s
[coprocessor-exec-truncated]:
  ../../../test/MC/TMS340/coprocessor-exec-truncated.txt

### Coprocessor status transfer

[`CMOVCS command [, ID]`][td] loads N, C, Z, and V from the high
four bits of the coprocessor result. Its first word is `0x0660`.
The low byte of the second word is `0x01`, with command bits
7-0 in the high byte. The last word holds ID and command bits
20-8.

[Round trips and CPU gating][coprocessor-status] and
[operand diagnostics][coprocessor-status-invalid] cover this form.
See TMS34020 p. 13-66. [TI manuals][guides]

[coprocessor-status]: ../../../test/MC/TMS340/coprocessor-status.s
[coprocessor-status-invalid]:
  ../../../test/MC/TMS340/coprocessor-status-invalid.s

### Single-register writes to the coprocessor

[`CMOVGC Rs, command [, ID]`][td] sends the 32-bit contents of
Rs. The first word is `0x0620` with Rs in bits 4-0. The second
word carries command bits 7-0 in the high byte. Its low byte
is zero. The last word carries ID and command bits 20-8.

[Round trips and CPU gating][coprocessor-write-one] and
[operand diagnostics][coprocessor-write-one-invalid] cover this form.
See TMS34020 p. 13-67. [TI manuals][guides]

[coprocessor-write-one]: ../../../test/MC/TMS340/coprocessor-write-one.s
[coprocessor-write-one-invalid]:
  ../../../test/MC/TMS340/coprocessor-write-one-invalid.s

### Two-register writes to the coprocessor

[`CMOVGC Rs1, Rs2, size, command [, ID]`][td] encodes both
registers. Size 0 transfers two 32-bit values. Size 1 transfers
one 64-bit value. The registers have independent bank bits. The first word
is `0x0640` with Rs1 in bits 4-0. The low byte of the second
word holds size in bit 7 and Rs2 in bits 4-0.

[Round trips and CPU gating][coprocessor-write-pair] and
[operand diagnostics][coprocessor-write-pair-invalid] cover
this form. See TMS34020 p. 13-69. [TI manuals][guides]

[coprocessor-write-pair]: ../../../test/MC/TMS340/coprocessor-write-pair.s
[coprocessor-write-pair-invalid]:
  ../../../test/MC/TMS340/coprocessor-write-pair-invalid.s

### Coprocessor register reads

[`CMOVCG Rd1 [, Rd2 [, size]], command [, ID]`][td] loads
one or two registers. A single destination selects size 0.
With two registers, omitted size selects size 1. If two
numeric fields follow Rd2 and the first is 0 or 1, it is
read as size. Spell out size and ID to disambiguate.

The first word is `0x0660` with Rd1 in bits 4-0. The low
byte of the second word is zero for size 0. For size 1 it
holds size in bit 7 and Rd2 in bits 4-0.

[Round trips and CPU gating][coprocessor-read] and
[operand diagnostics][coprocessor-read-invalid] cover these
forms. See TMS34020 pp. 13-59--13-60. [TI manuals][guides]

[coprocessor-read]: ../../../test/MC/TMS340/coprocessor-read.s
[coprocessor-read-invalid]:
  ../../../test/MC/TMS340/coprocessor-read-invalid.s

### Coprocessor-to-memory transfers

[`CMOVCM *Rd+, count, size, command [, ID]`][td] writes to
memory with postincrement. `CMOVCM -*Rd, count, size, command
[, ID]` uses predecrement. Both update Rd and move one
32-bit word per transfer. Size 0 accepts 1--32 words. Size 1
accepts 1--16 pairs and encodes twice the count. The maximum
count in either form encodes zero.

The first word is `0x06a0` or `0x06c0` with Rd in bits 4-0.
In the second word, bit 7 is size and bits 4-0 are the
encoded transfer count.

[Round trips and CPU gating][coprocessor-to-memory] and
[operand diagnostics][coprocessor-to-memory-invalid] cover
both forms. See TMS34020 pp. 13-61 and 13-63. [TI manuals][guides]

[coprocessor-to-memory]: ../../../test/MC/TMS340/coprocessor-to-memory.s
[coprocessor-to-memory-invalid]:
  ../../../test/MC/TMS340/coprocessor-to-memory-invalid.s

### Constant-count memory-to-coprocessor transfers

[`CMOVMC *Rs+, count, size, command [, ID]`][td] reads
from memory with postincrement. `CMOVMC -*Rs, count, size,
command [, ID]` uses predecrement. Both update Rs and use the
same count ranges and scaling as CMOVCM. The first word is
`0x0680` or `0x0820` with the encoded count in bits 4-0.
In the second word, bit 7 is size and bits 4-0 hold Rs.

[Round trips and CPU gating][memory-to-coprocessor] and
[operand diagnostics][memory-to-coprocessor-invalid] cover
both forms. See TMS34020 pp. 13-71 and 13-74. [TI manuals][guides]

[memory-to-coprocessor]: ../../../test/MC/TMS340/memory-to-coprocessor.s
[memory-to-coprocessor-invalid]:
  ../../../test/MC/TMS340/memory-to-coprocessor-invalid.s

### Register-count memory-to-coprocessor transfers

[`CMOVMC *Rs+, Rd, size, command [, ID]`][td] reads the
transfer count from Rd and updates Rs after each 32-bit
word. A zero count represents 32 words. For size 1 the
count register supplies twice the number of 64-bit values.

The first word is `0x06e0` with Rd in bits 4-0. In the
second word, bit 7 is size and bits 4-0 hold Rs. Their bank
bits are independent.

[Round trips and CPU gating][memory-to-coprocessor-reg] and
[operand diagnostics][memory-to-coprocessor-reg-invalid]
cover this form. See TMS34020 pp. 13-78--13-79. [TI manuals][guides]

[memory-to-coprocessor-reg]:
  ../../../test/MC/TMS340/memory-to-coprocessor-reg.s
[memory-to-coprocessor-reg-invalid]:
  ../../../test/MC/TMS340/memory-to-coprocessor-reg-invalid.s

## TMS34020 additions by manual entry

Use the TMS34010 summary (SPVU001A, sec. 12.3) for the common
instruction forms and the TMS34020 summary (SPVU019, sec. 13.2) for
the expanded ISA. The table indexes the additions in TMS34020
sec. 13.8. It uses `CMOVCM` as spelled in the detailed entries on
pp. 13-61 and 13-63. See the sections above for operand variants,
restrictions, and diagnostics. The [EMU fixtures][emulation-34020]
cover the TMS34020 operand added to the existing mnemonic.
[TI manuals][guides]

| TI entry | [TableGen records][td] | MC round trips |
| --- | --- | --- |
| ADDXYI | ADDXYI | [Fixture][coordinate-add-immediate] |
| BLMOVE | BLMOVE | [Fixture][block-move] |
| CEXEC | CEXECS, CEXECL | [Fixture][coprocessor-exec] |
| CLIP | CLIP | [Fixture][coordinate-clip] |
| CMOVCG | CMOVCG1, CMOVCG2 | [Fixture][coprocessor-read] |
| CMOVCM | CMOVCMPost32/64 | [Postincrement][coprocessor-to-memory] |
| CMOVCM | CMOVCMPre32/64 | [Predecrement][coprocessor-to-memory] |
| CMOVCS | CMOVCS | [Fixture][coprocessor-status] |
| CMOVGC | CMOVGC1 | [Single register][coprocessor-write-one] |
| CMOVGC | CMOVGC2 | [Two registers][coprocessor-write-pair] |
| CMOVMC | CMOVMCPost32/64 | [Postincrement][memory-to-coprocessor] |
| CMOVMC | CMOVMCPre32/64 | [Predecrement][memory-to-coprocessor] |
| CMOVMC | CMOVMCReg | [Register count][memory-to-coprocessor-reg] |
| CMPK | CMPK | [Fixture][compact-compare] |
| CVDXYL | CVDXYL | [Fixture][coordinate-convert-destination] |
| CVMXYL | CVMXYL | [Fixture][coordinate-convert-source-mask] |
| CVSXYL | CVSXYLrr | [Fixture][coordinate-convert-source-mask] |
| EXGPS, GETPS, RPIX | EXGPS, GETPS, RPIX | [Fixture][pixel-size] |
| FPIXEQ, FPIXNE | FPIXEQ, FPIXNE | [Fixture][pixel-search] |
| FLINE | FLINE | [Fixture][draw-fast-line] |
| IDLE | IDLE | [Fixture][emulation-34020] |
| LINIT | LINIT | [Fixture][draw-line-init] |
| MWAIT | MWAIT | [Fixture][memory-wait] |
| PFILL XY, TFILL XY | PFILLXY, TFILLXY | [Fixture][block-special-fill] |
| PIXBLT L, M, L | PIXBLTLML | [Fixture][pixel-block-masked] |
| RETM | RETM | [Fixture][monitor-return] |
| RMO | RMOrr | [Fixture][bit-scan] |
| SETCDP, SETCMP | SETCDP, SETCMP | [Fixture][coordinate-pitch] |
| SETCSP | SETCSP | [Fixture][coordinate-pitch] |
| SWAPF | SWAPF | [Fixture][swap-field] |
| TRAPL | TRAPL | [Fixture][software-trap-long] |
| VBLT B, L and VFILL L | VBLTBL, VFILLL | [Fixture][vram-block] |
| VLCOL | VLCOL | [Fixture][vram-block] |

## TI COFF object files

`llvm-mc -triple=tms340 -filetype=obj` emits little-endian TI COFF
relocatable objects. Use `-mcpu=tms34010` or `-mcpu=tms34020` to set
the CPU flags. `-mattr=-ti-coff` selects the earlier ELF object writer.

The writer uses Appendix A of TI SPVU004 for the headers, sections,
symbols, and relocations. Sections and symbol values use native bit
addresses. File pointers use bytes. PC-relative relocations patch
signed displacements in 16-bit words. Ordinary assembly objects
leave the optional header and line-number tables empty.
[TI manuals][guides]

[TI GSPA and GSPLNK 5.01][ti-reference-tools] provide reference objects
and mixed-object links for both CPUs. The file magic is `0x0090`.
GSPA `-v10` uses file flags `0x0110` and `-v20` uses `0x0120`. Both
use code-section flags `0x0420`. GSPLNK 5.01 uses the file flags to
interpret relocation addends. The writer records used sections and uses
zero pointers for absent relocation and line-number tables.
The GSPA reference objects include the three standard sections.

The [interoperability fixture][ti-coff-interop] checks the object
payloads and relocations from a caller that references `EXT` and
`DAT`. The mixed link puts `.text` at bit address `0x1000` and `.data`
at `0x2000`. A second object defines `EXT` on a `RETS` and `DAT`
on one long word. GSPLNK produces the same placed bytes with the
LLVM caller or callee as with two TI objects.

The [application link test][ti-coff-link] links LLVM startup, routine,
and data objects with GSPLNK 5.01. It checks the executable's entry,
section placement, serialized payloads, packed bit addresses, relocated
instructions, and diagnostics. It also verifies that GSPLNK extracts the
routine from a GSPAR 5.01 archive and leaves the unused member unlinked.
The fixture combines scalar, graphics, and processor-control instructions
and checks both absolute and PC-relative references across source files.

Chapter 5 of SPVU004 lists the supported directive groups:

- Sections and storage: `.text`, `.data`, `.sect`, `.bss`, and `.usect`.
  See `ti-sections.s` and `ti-bss.s`.
- Constants and space: `.byte`, `.word`, `.int`, `.long`, `.field`,
  `.float`, `.double`, `.string`, `.set`, `.space`, and `.bes`.
  See `ti-integers.s`, `ti-field.s`, `ti-float.s`, `ti-string.s`,
  `ti-set.s`, and `ti-space.s`.
- Alignment, linkage, and termination: `.align`, `.even`, `.global`,
  `.def`, `.ref`, and `.end`. See `ti-align.s`, `ti-externals.s`,
  and `ti-end.s`.

The Appendix B checks are in `ti-coff-debug-file.s`, `ti-coff-debug.s`,
and the debug linkage test. They cover `.file`, `.func`, `.endfunc`,
`.line`, `.block`, `.endblock`, `.sym`, `.stag`, `.utag`, `.etag`,
`.member`, and `.eos`.

Set `TMS340_TI_TOOLS` to the directory containing `gsplnk.exe` and
`gspar.exe` from the first Code Generation Tools 5.01 disk, and set
`TMS340_DOSBOX` to the path of the [DOSBox-X][dosbox-x] executable.
Run the TMS340 MC tests with both variables in the test environment.
The link test runs both CPUs when these paths are supplied.

The [debug linkage test][ti-coff-debug] uses the same TI tools to check
file records, functions, source lines, block scopes, and typed symbols
after linking. It covers register and stack locations, structure
bit-fields, unions, and enumerators. The tests compare the record
layout with GSPA 5.01 output and Appendix B of the TI assembly tools
guide. The TI C source debugger uses a development board or emulator
hardware, as described in the [TI debugger manual][ti-debugger].
For a TMS34010 instruction-step and memory check, set
`TMS340_GSPSIM` to the IBM PC `GSPSIM.EXE` from disk 1604811-1602
in the [1987 TI assembly tools archive][ti-simulator]. The test loads
the linked image, steps from its entry address, and checks the saved
PC, A0, and the pixel word.

[ti-simulator]:
  https://bitsavers.trailing-edge.com/components/ti/TMS340xx/
[ti-coff-debug]: ../../../test/MC/TMS340/ti-coff-debug-linked.test
[ti-debugger]: https://www.ti.com/lit/ug/spvu021a/spvu021a.pdf
[ti-coff-link]: ../../../test/MC/TMS340/ti-coff-link.test
[dosbox-x]: https://dosbox-x.com/
[ti-reference-tools]:
  https://bitsavers.org/components/ti/TMS340xx/TMS340_Tools_199011/
[ti-coff-interop]: ../../../test/MC/TMS340/ti-coff-interop.s

[guides]: https://bitsavers.org/components/ti/TMS340xx/
[td]: TMS340.td
[round-trip]: ../../../test/MC/TMS340/movk.s
[invalid]: ../../../test/MC/TMS340/movk-invalid.s
[move]: ../../../test/MC/TMS340/move.s
[move-invalid]: ../../../test/MC/TMS340/move-invalid.s
[movi]: ../../../test/MC/TMS340/movi.s
[movi-invalid]: ../../../test/MC/TMS340/movi-invalid.s
[movi-truncated]: ../../../test/MC/TMS340/movi-truncated.txt
[arith-reg]: ../../../test/MC/TMS340/arith-reg.s
[arith-reg-invalid]: ../../../test/MC/TMS340/arith-reg-invalid.s
[arith-compact]: ../../../test/MC/TMS340/arith-compact.s
[arith-compact-invalid]: ../../../test/MC/TMS340/arith-compact-invalid.s
[arith-extended]: ../../../test/MC/TMS340/arith-extended.s
[arith-extended-invalid]: ../../../test/MC/TMS340/arith-extended-invalid.s
[arith-extended-truncated]:
  ../../../test/MC/TMS340/arith-extended-truncated.txt
[arith-unary]: ../../../test/MC/TMS340/arith-unary.s
[arith-unary-invalid]: ../../../test/MC/TMS340/arith-unary-invalid.s
[arith-multiply]: ../../../test/MC/TMS340/arith-multiply.s
[arith-multiply-invalid]: ../../../test/MC/TMS340/arith-multiply-invalid.s
[arith-divide]: ../../../test/MC/TMS340/arith-divide.s
[arith-divide-invalid]: ../../../test/MC/TMS340/arith-divide-invalid.s
