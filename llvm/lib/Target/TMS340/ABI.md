# TMS340 C ABI

## References and scope

Use the August 1988 TMS34010 C Compiler Reference Guide (SPVU005A),
chapters 4-6, for the documented calling and language conventions.
The December 1986 TMS34010 C Compiler User's Guide (SPVU005) is the
earlier edition. The August 1990 TMS340 Family Graphics Library User's
Guide (SPVU027), section 3.7.1, explains the shared register convention
for code called by the family compiler.

The TMS34020 Software Development Board User's Guide, p. vi, identifies
SPVU020 as the family compiler manual. The available family evidence is
SPVU027, the November 1990 TI Family Code Generation Tools 5.01 compiler
and runtime headers, and the family source debugger guide (SPVU021A).
The referenced edition of SPVU020 was unavailable. The reference C
fixture was compiled with GSPCL 5.01 in both `-v10` and `-v20` modes.
The two modes agreed on the exercised scalar, record, and call layouts.
Use the observed family convention where it differs from SPVU005A.

## Instruction set constraints

Both processors address memory in bits. A word is 16 bits. The low
bits of a little-endian value occupy the lower bit addresses. A data
address can select an individual bit and instruction addresses are
word aligned. A hardware `CALL` pushes a 32-bit return PC onto the
downward-growing system stack. `RETS n` pops the PC and skips another
`n` 16-bit words. The ISA assigns the hardware SP to the register
shared by A15 and B15. See SPVU001A sections 3.3.1 and 12.8 and
SPVU019 sections 3.9.1 and 13.9 for the architectural stack rules.

## Types and data layout

SPVU005A sections 4.2-4.6 and 5.1.5-5.1.7 describe types and layouts.
The 5.01 `limits.h`, `float.h`, and `stddef.h` corroborate the scalar
widths and library types.

| C type | Value or representation width |
| --- | --- |
| Plain char, signed char, unsigned char | 8 bits, plain char is signed |
| Signed and unsigned short | 16 bits |
| Signed and unsigned int and long | 32 bits |
| Data and function pointer | 32 bits, native bit address |
| Float | 32 bits |
| Double and long double | 64 bits |
| Size type | 32-bit unsigned int |

- A null pointer is all zero. Pointer-to-integer casts expose the
  native bit address. Character indexing adds eight bits. Record
  arrays scale by the full packed bit stride. The project uses signed
  32-bit pointer differences measured in elements. Pointer arithmetic
  and conversions must preserve the low address bits through lowering.
- Use the family compiler's allocation alignment for independent
  objects. In both modes GSPCL 5.01 emits 16-bit alignment for char
  and short, and 32-bit alignment for int, pointers, and the tested
  37-bit record and its array. Reserve the requested payload and align
  the start of the next object independently. SPVU005A describes an
  older 16-bit minimum and rounding of standalone storage to words.
- Pack fields from lower to higher bit addresses in declaration
  order. Bit-fields can cross words and occupy their declared width,
  up to 32 bits. Plain integer bit-fields are signed. A zero-width
  field adds no padding under the TI layout. Union members start at
  offset zero and the largest member sets the payload size.
- An enum with a negative enumerator occupies 32 bits. An enum
  whose values are all nonnegative uses the smallest unsigned
  representation that holds them. The family compiler reports the
  packed width in the object debug record. Pin C enum promotion
  with later mixed-language tests.
- The example record has fields at bits 0, 8, 11, and 21, a 37-bit
  stride, and 74 payload bits for two elements. For the project,
  `sizeof` rounds the bit extent up to an eight-bit byte as specified
  by SPVU005A section 4.5. GSPCL 5.01 reports 4 for this record in
  both modes. LLVM lowering must carry exact bit offsets and strides
  where subsequent arithmetic needs them. The initial contract
  reserves addressable bit-fields as a later language extension.

## Ordinary calls

SPVU005A sections 5.1.2, 5.2, 5.3, and 5.4.1 describe the two
stacks, preservation, and symbol spelling. SPVU027 section 3.7.1
clarifies the shared family field-state convention.

- SP is the downward-growing system stack. A14 (STK) is the
  upward-growing program stack. A13 (FP) marks the bottom of the
  current local frame. Both stacks must start aligned to 32 bits in
  the project. Return PCs and saved registers use the system stack.
  Calls place parameters and local storage on the program stack.
- Before passing arguments or reserving a stack result, the caller
  prepares the program stack. Reserve any floating result slot
  first, save the resulting A14 on the system stack, and push the
  arguments right to left on the program stack. A 32-bit first
  argument with no hidden argument is at FP minus 32 bits. Narrow
  integers are sign- or zero-extended to a 32-bit slot and pointers
  occupy a 32-bit slot. A callee that needs FP saves the old FP and
  makes the incoming STK its FP. Locals use nonnegative bit offsets.
- Integer and pointer results use A8. Ordinary calls preserve
  A0-A7 and A9-A13. If a call saved STK, the callee reloads it from
  the system stack before restoring registers and executes `RETS 2`.
  A callee without arguments or a stack result undoes its local
  allocation and returns with `RETS 0`.
  The project preserves B0-B14 across ordinary calls. Documented
  graphics interfaces can declare B-register or I/O state changes.
- Field 1 is 32 bits and zero-extended at ordinary call boundaries.
  Field 0 and arithmetic flags are volatile. SPVU005A p. 5-10 names
  FE0 in its return rule. SPVU027 pp. 3-16-3-17 explicitly requires
  FE1/FS1 and leaves FE0/FS0 to the callee. The 5.01 reference code
  also leaves its last signed field-0 access in effect. Compiler
  byte stores and signed byte loads use fixed-width MOVB. Unsigned
  byte loads and halfword accesses set and consume field 0 together.
  These sequences leave field 1 at 32 bits across memory accesses,
  calls, system-stack saves, and return.

  Morton's archived `crt0.g` initializes field 0 to signed 16 bits
  and field 1 to unsigned 32 bits. His `dm.c` restores the signed
  16-bit field 0 after temporary byte accesses. The archived
  description reverses the field sizes. The [Morton sources][morton]
  are historical references. The call-boundary rule above follows TI
  SPVU027 and the two GSPCL 5.01 modes.
- Prefix external C function and object names with an underscore
  in TI COFF. Handwritten assembly can use `.global` or the
  corresponding `.def` and `.ref` directives.

## Aggregates, variable arguments, and floating values

- Pass a by-value aggregate in a contiguous program-stack slot.
  The older SPVU005A section 5.3 specifies 16-bit rounding. Family
  5.01 passes the 37-bit reference argument in a 64-bit slot on both
  CPUs. Use 32-bit slot rounding for the family ABI. Copy exactly
  the record payload into the caller-provided result object.
- For an aggregate result, push a 32-bit destination bit address
  after the declared arguments. The hidden destination is at FP
  minus 32 bits. A zero destination suppresses the copy. The
  reference call passes its actual destination, and the reference
  callee checks for zero. See SPVU005A section 5.3.5.
- Use the family 5.01 `stdarg.h` rule for the initial scalar
  implementation. The cursor starts at the last named argument and
  moves toward smaller bit addresses. Promoted integers and
  pointers consume 32 bits, and double values consume 64 bits.
  `float` in an ellipsis uses the default promotion to double.
  Establish aggregate variadic behavior before exposing it.
  See SPVU005A section 6.1.6 and the 5.01 header.
- Reserve a caller-owned 32-bit slot for a float result and a
  64-bit slot for a double result. The ordinary callee writes the
  reserved slot and restores the post-reservation program stack
  pointer. SPVU005A sections 5.3 and 5.7 describe the older
  double-argument convention. The family compiler uses a 32-bit
  slot for a named, prototyped float. Use default promotions for
  variadic or unprototyped calls.

## Interrupts and runtime

- The ISA saves PC and ST on interrupt entry. Use `RETI` to restore
  both. Save every register the handler or its callees may clobber,
  including A8, and balance both stacks. Establish the ordinary
  field-1 state before calling C. On resumption restore the entire
  interrupted status, including both fields. SPVU005A section 5.5
  distinguishes reset startup from ordinary handlers. See also
  SPVU001A section 3.3.1.2 and SPVU019 sections 3.9.1.2 and 6.5.
- TI startup initializes both stacks before calling `_main`.
  Legacy `c_int00` serves as the reset entry. `.cinit` records
  describe data to copy to RAM, with a size in words and a
  destination bit address. The project startup must also implement
  C zero initialization. See SPVU005A sections 5.1.4 and 5.8.
  For a writable 32-bit integer, both modes of GSPCL 5.01 reserve
  `.bss symbol,32,32`. A nonzero initializer adds a `.cinit` record
  containing the 16-bit count 2, a 32-bit destination bit address,
  and the 32-bit value. The scalar load and store use field 1.
  The C test startup clears the global, then processes the ROM-model
  table supplied by TI GSPLNK `-c`. Byte and halfword globals use
  16-bit alignment, and a nonzero initializer occupies one word in
  the table. For a byte the high eight bits of this word are padding.
- Ordinary library routines use the public call convention. TI
  floating expression helpers use their own stack protocol. They
  consume operands and leave results on the program stack, with
  comparisons returning in A8 and status. See SPVU005A sections
  5.7.2-5.7.4. TI 5.01 ships multiple float formats and libraries.
  Use the software IEEE variant (`-mf`) as the project's later
  floating baseline. Prove each runtime helper interface before
  selecting it and keep coprocessor-specific modes explicit.

## Reproducing the probes

The [assembly fixture][asm] defines the caller and the callee in
separate objects. It passes a signed narrow argument and a pointer
to the second packed record, then calls a zero-argument leaf
through a relocated function pointer. The [link test][linked]
checks both CPU modes with TI GSPLNK 5.01. The execution checks
observe the two results, the restored frame and stack pointers,
preserved A7, the A8 result, and the final field-state bits.

Set `TMS340_TI_TOOLS` and `TMS340_DOSBOX` as described in [ISA.md].
Set `TMS340_GSPSIM` to the TI 1987 simulator for TMS34010 execution.
Set `TMS340_MAME` to the MAME executable for TMS34020 execution
(tested with MAME 0.289). The MAME test supplies a synthetic reset
loop and loads the linked fixture into RAM. Both runners are
external to LLVM.

To reproduce the compiler observations, copy the [reference C
fixture][ref] to `ref.c` alongside the original 5.01 `stdarg.h`.
Run `gspcl -v10 -k -g -n ref.c` and `gspcl -v20 -k -g -n ref.c`,
saving each generated assembly listing before the next run.

[SPVU005A, 1988 C compiler guide][c1988] |
[SPVU005, 1986 C compiler guide][c1986] |
[SPVU027, family graphics library][graphics] |
[SPVU021A, family debugger][debugger] |
[SPVU001A and SPVU019, processor guides][isa-guides] |
[TI 5.01 code generation tools and headers][tools]

[ISA.md]: ISA.md
[asm]: ../../../test/MC/TMS340/ti-abi-probe.s
[linked]: ../../../test/MC/TMS340/ti-abi-linked.test
[ref]: ../../../test/MC/TMS340/Inputs/ti-abi-reference.c
[c1988]:
  https://tms34020.uav.nl/TMS34010_C_Compiler_Reference_Guide_1988.pdf
[c1986]:
  https://archive.org/details/bitsavers_tiTMS340xxilerUsersGuide_4615125
[graphics]: https://www.tij.co.jp/jp/lit/ug/spvu027/spvu027.pdf
[debugger]: https://www.ti.com/lit/ug/spvu021a/spvu021a.pdf
[isa-guides]: https://bitsavers.org/components/ti/TMS340xx/
[tools]: https://bitsavers.org/components/ti/TMS340xx/TMS340_Tools_199011/
[morton]:
  https://git.wut.ee/arti/vt1200/src/branch/master/tools/tms34010-gcc-akpm
