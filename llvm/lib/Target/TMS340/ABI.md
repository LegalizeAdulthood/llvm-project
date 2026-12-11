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
- GSPCL 5.01 aligns standalone objects smaller than 32 bits to 16 bits
  and objects of at least 32 bits to 32 bits. This includes byte
  arrays and records.
  Its automatic objects follow the same minimums. This allocation
  alignment does not add padding to members, elements, or C type
  sizes. SPVU005A describes word alignment and standalone word
  rounding in sections 4.3 and 5.1.6.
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

## Pointer representation in LLVM

SPVU005A sections 4.3-4.4 and 5.1.7 specify 32-bit bit addresses,
integer conversions, and contiguous array elements. LLVM's
[GetElementPtr guide][gep] describes byte-based layout, provenance,
and overflow. IR retains that layout. An i8 array has a one-byte
stride and an i32 array has a four-byte stride. Clang emits ordinary
GEPs and computes pointer differences in elements.

The IR pointer value is the native address rotated right three bits.
Its low 29 bits count bytes and its high three bits retain the bit
position within a byte. Rotating left three bits recovers the native
address. Zero represents null in both forms. Within a byte-aligned
array, adding a byte displacement and decoding advances the native
address by eight times that displacement. This also holds for
negative displacements. Same-array differences cancel the base and any
common bit position before division by the element size.

- Object bounds, one-past rules, and provenance follow LLVM and C.
  Accesses require a live object. C casts to integers expose the
  native bits at pointer width before resizing. Casts from integers
  resize first, then decode.
- A 32-bit native address covers 512 MiB of byte-addressable storage.
  A byte-layout object and its one-past address must fit within that
  range. Non-inbounds GEP retains ordinary 32-bit IR arithmetic.
  Unsigned native address arithmetic in C wraps modulo 2^32 bits.
- C pointer objects, scalar call arguments and results, and COFF
  relocations store native addresses. Clang emits i32 for scalar
  pointer storage, so integer loads, byte copies, and SROA see the
  native bytes. Address space 1 carries the representation conversion
  in relocatable constants. Memory accesses and GEPs use address
  space 0. Constant arithmetic on a symbolic integer address uses
  bit addends. A constant cast back to a pointer based on a symbol
  requires an addend divisible by eight.
- Direct global relocations and frame displacements already carry
  bit offsets. Indirect accesses decode the IR pointer before
  accessing memory. Global and stack layouts measure size and
  alignment in bytes. Scalar type alignment is one byte so pointers
  to packed record members can be dereferenced across C files.
  Independently allocated objects use the size-based alignment above.
- The model covers byte-layout objects. Packed records with sub-byte
  strides and aliases between overlapping bit windows require
  lowering and alias semantics that account for bit intervals. The
  representation retains all address bits for native conversions
  and ABI exchange.

Morton's GCC fork scales subscripts, increments, and differences in
`c-typeck.c`. Its `fold-const.c` adjusts bit positions and restricts
mixed address/integer folding. `expr.c` and `explow.c` scale memory,
block-copy, and stack addresses during expansion. These paths identify
where unit assumptions matter. The LLVM model keeps byte-based
optimizer reasoning and converts at native boundaries. See the
[archived source mirror][morton].

## Native device and bit-field access

C volatile bit-field loads and stores use the declared field width.
A field can cross a word boundary. Clang accesses fields wider than
32 bits in consecutive parts, starting at the lowest bit address.
A write changes only the addressed bits. A compound assignment reads
the field and then writes it.

Convert a native bit address to `volatile T *` for byte-aligned
device accesses of the register's documented width. PSIZE is a
16-bit register at `0xC0000150` on both processors. The execution
test writes 2 and 8, reads each back, and checks the final register
value with assembly. See the [TMS34010][psize10] and
[TMS34020][psize20] register descriptions.

Pointer and integer conversions carry all 32 address bits, including
the low three bits and null. A function pointer denotes an instruction
address with 16-bit alignment. A data pointer can carry an arbitrary
bit address for conversion or ABI exchange. Typed memory accesses in
the byte-layout model require byte-aligned addresses. For a field with
an arbitrary bit position or width, use these two Clang builtins.

```c
unsigned __builtin_tms340_read_bits(unsigned address, unsigned width);
void __builtin_tms340_write_bits(unsigned address, unsigned width,
                                 unsigned value);
```

The first argument is a native bit address. Width must be an integer
constant from 1 through 32. Reads zero-extend the field. Writes use the
low width bits of value and preserve the surrounding bits. Each
operation is volatile and the compiler treats it as potentially
overlapping ordinary memory. Code generation emits a field-0 SETF
and a single MOVE together, preserving field 1. Use only widths and
addresses supported by the addressed device.

## Linear pixel loads and stores

`tms340_get_pixel(bit_address)` emits `PIXT *Rs, Rd` on either CPU.
PSIZE determines the pixel width and the required alignment of the
native bit address. The destination gets the zero-extended pixel and
the instruction updates the overflow flag. The access remains ordered
with graphics register writes even if the returned value is unused.
See the linear PIXT forms in SPVU001A and SPVU019.

Include `<tms340_graphics.h>` and call
`tms340_put_pixel(bit_address, color)` on either CPU. The first
argument is a native unsigned 32-bit bit address. Cast a framebuffer
pointer to `uintptr_t` before adding a bit offset. Supply an address
aligned to the current PSIZE in bits. The pixel comes from the low
PSIZE bits of `color`.

The compiler emits one `PIXT Rs, *Rd`. PSIZE selects the width, CONTROL
selects raster processing and transparency, and PMASK selects the
protected planes. Set up these registers before drawing. The operation
can read and write the destination and is ordered with surrounding
memory accesses. It uses two A-file operands in C and preserves the
B register bank and both field settings. See SPVU001A section 7.3 and
SPVU019 page 13-207 for the linear PIXT form.

Ordinary interrupts are serviced at the PIXT instruction boundary.
The interrupt entry ABI preserves the live operands and both register
banks. A handler that changes the graphics I/O registers must restore
the settings needed by the interrupted drawing code. The linked tests
exercise an interrupt between pixel stores as well as a pixel store
in the handler.

## Linear pixel copy

`tms340_copy_pixel(destination, source)` emits `PIXT *Rs, *Rd` on either
CPU. Both native bit addresses must be aligned to PSIZE. The instruction
reads the source, applies the configured raster processing and
transparency in CONTROL, and observes PMASK. It may read the old
destination as well as write it. The B registers and both field
settings are preserved.

## Linear rectangle fill

`tms340_fill_rect(destination, pitch, width, height, color)` uses
`FILL L` with DADDR, DPTCH, DYDX, and COLOR1. See the graphics
instruction and operand register descriptions in SPVU001A and SPVU019.
Supply the pixel replicated throughout the 32-bit color word, for
example `0x55555555` for color 5 at PSIZE=4. The pitch must cover a row
and the destination and pitch must be aligned to PSIZE. Use the
forward, replace configuration documented in `<tms340_graphics.h>`.

Code generation saves the B registers used for setup or changed by
the instruction, including the TMS34010 scratch registers, and
restores them on return from the operation. Arithmetic flags are
clobbered by register setup.

## Linear rectangle blit

`tms340_blit_rect(destination, destination_pitch, source, source_pitch,
width, height)` emits `PIXBLT L, L` on both CPUs. Each surface has its
own bit pitch. The rectangles must not overlap. The dimension,
alignment, and graphics state requirements match linear fill. Code
generation preserves B registers around the block transfer.

## Surface pixel operations

A `tms340_surface` describes a bit origin, bit pitch, dimensions, and
pixel width. `tms340_point` uses signed 16-bit coordinates and
`tms340_rect` uses half-open bounds. The surface load, store, and copy
operations convert XY to a linear bit address and reuse the existing
PIXT intrinsics. On TMS34010, 32-bit pixels use field transfers. A load
outside the surface returns zero and an out-of-bounds write has no
effect. Copy requires equal pixel widths. A clip applies to writes.

The surface functions support replace and transparent-zero modes. They
temporarily select the pixel size and clear the plane mask. They save
and restore graphics I/O state, preserve the non-graphics CONTROL
bits, and wait for posted state writes on TMS34020. A drawing interrupt
handler must restore the interrupted graphics state.

Surface fills intersect their half-open area with the surface and any
clip. Blits translate a source rectangle into the destination, keeping
both pitches independent. Blits require disjoint source and destination
pixels and equal widths. A binary mask uses source coordinates and
skips clear bits or pixels outside the mask. Transparent mode also
skips zero-valued source pixels. Clang uses native block operations for
eligible fills and opaque, unmasked blits.

Surface lines include both endpoints. Ties step along both axes toward
the second endpoint. When clipped, the line retains the phase of the
unclipped segment. Clang uses LINE for eligible in-bounds lines on a
surface with a power-of-two bit pitch and restores CONVDP. Otherwise
it draws the visible pixels with the same decision rule. The processor
manuals specify the [line decision variable][line10] and the
[destination pitch conversion][conv20].

The rectangle query returns a half-open intersection, with a zero
rectangle for empty or edge-only intersections. The pixel query searches
left to right over a bounded row span, truncates the key to the pixel
width, and returns the first zero-based match offset with its found flag.
An empty span, a start outside the surface, or a miss yields a clear
found flag and a zero offset. Queries preserve framebuffer contents.

## Byte-layout records

Ordinary members are contiguous, including nested records and arrays.
GSPCL 5.01 emits an 11-byte record for a char, int, pointer, and short,
with member offsets of 0, 1, 5, and 9 bytes. An array of two such
records has size 22. LLVM uses an 11-byte stride and decodes the
computed address for the access.

TI COFF stores the pointer field at its exact byte offset even when
it crosses a word boundary. Emit the initializer with packed field
directives and preserve the same bytes and relocation bit offsets in
direct object output. The ROM loader copies complete words. Padding
the last word does not change the C object size. If a large record
requires several copy entries, the next entry overwrites any
intermediate padding byte.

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
- Direct calls use `CALLA`. Indirect calls use register `CALL` after
  converting the IR pointer to a native bit address. Both forms use
  the same argument slots, preserved registers, and return rules.
- For static frames, A14 advances by the frame size in bits. Frame
  accesses beyond a signed 16-bit displacement use a register for the
  full native address. Large frames reserve a spill slot within reach
  of A13 for temporary register scavenging. Dynamic program-stack
  allocation is currently unsupported.
- Integer results of up to 32 bits and pointer results use A8. A0-A7
  and A9-A13 are callee-saved, with the 64-bit return rule below. If a
  call saved STK, the callee reloads it from the system stack before
  restoring registers and executes `RETS 2`.
  Every variadic call saves STK, including a C23 call with zero
  arguments. A fixed-signature callee without arguments or a stack
  result undoes its local allocation and returns with `RETS 0`.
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

## Inline assembly in C

With the integrated assembler enabled, Clang uses TI syntax and checks
each instruction against the selected CPU. For example, `IDLE` requires
`-mcpu=tms34020`.
Firmware control instructions such as `DINT` and `EINT` must be written
explicitly. Use `asm volatile` when an instruction has an external
effect.

| Constraint | Operand |
| --- | --- |
| `r` | An integer up to 32 bits or a pointer, in the A register file |
| `p` | A native bit address in the A register file |
| `I` | A constant from 1 through 32, for example for `ADDK` |
| `J` | A signed 16-bit constant |
| `i`, `n` | An immediate or a known integer constant, respectively |

Pointer register operands carry native bit addresses. Use an address
register in the template, for example `MOVE %0,*%1,1`. List `memory`
when the block accesses memory through that register. Use `+` for a
read/write operand, a number or `[name]` to tie an input to an output,
and `&` if the output is written before all inputs are read.

The compiler assumes each block can change the arithmetic flags and
field 0. Register clobber names accept TI's uppercase spelling and the
lowercase spelling. The names `A15`, `B15`, and `SP` denote the same
system stack pointer. Avoid clobbering reserved registers, including SP,
A13, A14, and the B register file. Fixed register operands use A0-A12.

Field 1 must stay 32-bit and zero-extended. Function-scope inline
assembly rejects instructions that replace this state, including
`EXGF` on field 1 and `PUTST`. Use a separate assembly routine for
whole-status changes or temporary field-1 changes, with the C field-1
setting restored before returning.

## 64-bit integers

The project adds a calling convention for `long long`. A 64-bit
argument uses two consecutive 32-bit program-stack words, low word
first. A 64-bit return places the low word in A8 and the high word
in A9. A9 is volatile for these calls. Standalone 64-bit objects use
32-bit allocation alignment.

The integer builtins archive supplies multiplication, signed and
unsigned division and remainder, and variable shifts. The multiply
helper uses an even-destination `MPYU` pair for the low-word
product. The division helpers use the same argument/return ABI.
`__udivmoddi4` takes a native bit pointer to an eight-byte remainder
object. A zero pointer requests only the quotient.

## Aggregates, variable arguments, and floating values

- Pass a by-value aggregate in contiguous program-stack storage.
  The older SPVU005A section 5.3 specifies 16-bit rounding. Family
  5.01 passes a single-short record in a 32-bit slot and the 37-bit
  reference argument in a 64-bit slot on both CPUs. Within an argument
  the caller pushes the low-addressed word first. A partial final word
  contains the remaining payload bytes and zero-filled slot padding.
- For an aggregate result, push a 32-bit destination bit address
  after the declared arguments. The hidden destination is at FP
  minus 32 bits. The callee writes only the record payload into the
  caller-owned result object. A zero destination discards the result.
  Clang represents the argument as `byval` and the result as
  `sret`. The backend redirects a zero destination to local stack
  storage. See SPVU005A section 5.3.5.
- The family 5.01 `stdarg.h` represents `va_list` as a `char *`.
  `va_start` stores the native bit address of the last named
  argument. In a C23 function with no named arguments the cursor
  starts at the boundary just above the unnamed slots. For promoted
  integers and pointers, `va_arg` retreats 32 bits before loading.
  `va_copy` copies the cursor, and `va_end` needs no cleanup.
  See SPVU005A section 6.1.6 and the 5.01 header.
- Software arithmetic uses IEEE binary32 for `float` and binary64
  for `double` and `long double`. The current runtime rounds to nearest
  with ties to even. It represents signed zero, infinities, NaNs, and
  subnormals. Floating-to-integer casts truncate toward zero for
  representable values.
- A named float uses one 32-bit slot. Double occupies two words with
  the low word first. Default promotions pass a variadic float as a
  double, which `va_arg` reads by stepping back 64 bits. Variadic
  records await their ABI lowering.
- Before saving STK, reserve a caller-owned 32-bit slot for a float
  result or a 64-bit slot for a double result. The callee stores the
  result below the saved STK and returns with `RETS 2`, even with
  zero declared arguments. The caller pops the result from the
  program stack. TI GSPCL 5.01 in software IEEE mode (`-mf`) uses this
  convention on both CPUs. See SPVU005A sections 5.3 and 5.7.

## Interrupts and runtime

- Declare a vector entry point with
  `__attribute__((interrupt)) void handler(void)`. Clang records the
  entry ABI as the LLVM function attribute `"tms340-interrupt"`.
  Install the function address in the appropriate vector. Call
  ordinary C helpers from the handler and enter the handler through
  the vector. Use separate reset startup code to initialize the stacks.
- Hardware stacks PC and ST on ordinary interrupt entry. The compiler
  saves A0-A14 and B0-B14 on the system stack, including the A8/A9
  result registers and A14 program-stack pointer. It establishes
  zero-extended 32-bit field 1 before entering the C body. The frame
  restores both banks before `RETI` restores PC and the complete ST,
  including the arithmetic flags, interrupt enable and both fields.
  TI specifies register preservation in SPVU005A section 5.5.
  See also SPVU001A section 3.3.1.2 and SPVU019 sections 3.9.1.2 and 6.5.
- Handlers borrow the interrupted A14 and SP. Budget at least 128 bytes
  on the system stack per entry for both banks and the basic hardware
  frame, plus the handler's calls and any extra hardware restart state.
  The program stack needs space for the handler's local and outgoing
  frames. The compiler leaves maskable interrupts disabled by entry.
  Firmware that enables nesting must reserve space for every level
  and handle reentrancy. Reset and unstacked NMI use separate entry code.
- The linked execution fixture uses `TRAP 1` on both CPUs to enter
  with nondefault field widths. It checks the exact interrupted
  status, live registers in both banks, and the resumed C result.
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
- The compiler-rt archive uses the public call convention for
  software arithmetic, comparisons, and conversions. TI's expression
  helpers use their own stack protocol with comparisons returning in
  A8 and status, as described in SPVU005A sections 5.7.2-5.7.4.

## Freestanding C++ ABI

TI SPVU005A documents the data layout, call convention, and ROM-model
initialization for C. TI describes its TMS340 compiler as ANSI C in
SPVU021A section 5.2. Those sources leave C++ layout and mangling,
constructor tables, and destruction hooks unspecified.

Clang uses the [Itanium C++ ABI][itanium-cxx] for mangling and
non-polymorphic class construction and destruction. The ordinary
TMS340 C convention carries the implicit `this` pointer and explicit
parameters. Packed records passed by value use the same bit addresses
and argument slots as C. External `extern "C"` names use TI's leading
underscore.

Initialize both stacks, clear BSS, and process the TI `.cinit` records
before calling `tms340_cxx_init`. Default-priority initializers use
32-bit function bit addresses in `.pinit`. They execute in source
order within a translation unit and in linked object order across
translation units. This section and its bookends are the project's
static startup convention. After the application returns, call
`tms340_cxx_fini` to run destructors in reverse registration order.

Compile with `-ffreestanding -fno-exceptions -fno-rtti` and
`-fno-threadsafe-statics` for the single-threaded runtime. This subset
covers automatic objects, file- and function-scope static objects,
and ordinary methods. It excludes RTTI, exceptions, explicit
constructor priorities, COMDAT-dependent initialization, and a
hosted C++ library. Use automatic or static storage by default.
Applications supply any heap and `operator new` or `operator delete`
they use.

[itanium-cxx]: https://itanium-cxx-abi.github.io/cxx-abi/abi.html

## C debug information

Clang `-g` emits TI COFF symbolic debug records, the same format as the
TI assembly directives. The object writer and assembly output both
describe the primary source file using its basename, with up to 14
bytes in the `.file` auxiliary entry. Function start and end lines are
absolute. Instruction line entries are one-based relative to the
function start. Addresses and function extents are in bits.

At `-O0`, function-scope arguments and locals with stable locations
use signed bit offsets from A13 or COFF register numbers. The register
numbers are A0-A15 = 0-15 and B0-B14 = 16-30, with B15 sharing A15.
Type records cover supported scalar types, pointers, structs, and
unions, including aggregate member bit offsets and sizes.

The TI 5.01 `.endfunc` fields populate the `.bf` auxiliary entry with
the saved-register mask and frame size in bits. Mask bit 14 describes
the saved incoming A14. Function scope, source lines, and stable
locations can be inspected using the TI COFF debugger format.
Nested C scopes, inline frames, and optimized C local locations are
outside this coverage. Global variable records are available at both
optimization levels.

The [mixed graphics test][mixed-debug] links `paint.c` and `fill.s`
as separate objects. The assembly function saves A0, A1, and A13 on
the system stack, uses A13-relative argument slots, and restores the
incoming A14 before returning. Its debug records describe the saves,
the argument slots, and the pixel cursor in A0. Both CPUs check the
linked source and frame records and execute the loop. At `-O2`, the
test compares linked code bytes and checks the framebuffer with and
without debug records.

[mixed-debug]: ../../../../clang/test/CodeGen/TMS340/graphics-debug.test

### C++ callers

TI COFF represents ordinary C++ class instances with structure tags.
The member records describe the offset and size of each supported
instance field in bits. Static members have separate storage. The
implicit `this` argument uses a pointer to the same tag as the object.

The [C++ graphics test][cxx-debug] calls `fill.s` through an `extern "C"`
declaration. It checks the linked method and assembly frames, the
class layout, and the framebuffer on both processors. The class
records cover instance layout for non-polymorphic classes.

[cxx-debug]: ../../../../clang/test/CodeGen/TMS340/cxx-graphics-debug.test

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
[gep]: ../../../docs/GetElementPtr.md
[debugger]: https://www.ti.com/lit/ug/spvu021a/spvu021a.pdf
[isa-guides]: https://bitsavers.org/components/ti/TMS340xx/
[line10]:
  https://bitsavers.computerhistory.org/components/ti/TMS340xx/1988_TI_TMS34010_Users_Guide.pdf#page=80
[conv20]:
  https://retronn.de/ftp/docs/pc_hardware/TIGA/TMS34020_Users_Guide_Aug90.pdf#page=122
[psize10]:
  https://www.transputer.net/mtw/rg-750/doc/tms34010/t34010ug.pdf#page=136
[psize20]:
  https://retronn.de/ftp/docs/pc_hardware/TIGA/TMS34020_Users_Guide_Aug90.pdf#page=170
[tools]: https://bitsavers.org/components/ti/TMS340xx/TMS340_Tools_199011/
[morton]:
  https://git.wut.ee/arti/vt1200/src/branch/master/tools/tms34010-gcc-akpm
