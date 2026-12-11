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

## TMS34082 runtime

Build with `--fpu=tms34082` to install `lib/built82.lib`. Compile the
selected application files with `-mcpu=tms34020 -mfpu=tms34082` and pass
`-lbuilt82.lib` to GSPLNK. This selects the TMS34082 implementation of
arithmetic, ordered comparison and scalar conversion helpers through
distinct symbols. The archive also provides the software helpers for
ordinary objects and for fallback.
The external link step is the same as for `builtins.lib`.

Before calling opt-in code, configure the TMS34082 for coprocessor
ID 0, IEEE mode (FAST clear), nearest-even rounding (RND1:RND0 clear)
and interrupt-free operation (exception enables 31:21 clear). The
fixture uses CONFIG value 0x24 with the reset pipeline settings and
least-significant-word-first transfers. Board startup must preserve
its required pipeline and bus configuration. Binary64 requires LOAD
set so that each host pair transfers the low word first. See the
TMS34082 Designer's Handbook, Table 4-4 and pp. 5-17, 7-14, 7-25,
7-119 and 7-121.

The runtime reserves RA0, RB0, RA1 and FPU status as volatile. The
direct multiply-add sequence also uses RA2. Firmware must serialize
access to this coprocessor. Keep interrupt handlers
and their callees on software floating point unless they preserve
the FPU configuration, status and registers. The normal C calling
convention stays in effect. The fast path accepts same-sign normal
inputs whose exponents exclude possible overflow. Other values
tail-call the software helper using the original arguments and
result slot. TI's compiler uses `-mc` for the corresponding workflow
(SPVU021A, pp. 3-9 to 3-10).

The `fpu-addsf3-link.test` and `fpu-adddf3-link.test` fixtures link
images with finite values, a rounding tie, and IEEE edge cases.
The binary64 fixture also calls C from assembly and compares both
words of each result. Run the images on a configured TMS34020/TMS34082
and check for 42 at RESULT when execution reaches DONE. Separate
images exercise the software fallback in MAME.

Subtract, multiply and divide use inputs with unbiased exponents
between -30 and 30 for binary32 and -250 and 250 for binary64. This
keeps nonzero results normal and finite, including in a near
cancellation. Exact cancellation uses the software subtract helper
to preserve the sign of zero. Other inputs use software, including
division by zero, subnormals, infinities and NaNs. The fixtures
compare both precisions with software, including `long double` where
it shares the binary64 representation.

The comparison helpers read the FPU's less-than and equal status
bits for normal operands in the same exponent intervals. Other inputs
use compiler-rt's comparison helpers, including both possible
unordered return values. Unordered tests and strict floating-point
code use software.

The conversion helpers use `CVIF` and `CVID` for signed 32-bit inputs,
and `CVFD` and `CVDF` for supported normal floating-point operands.
`CVFI` and `CVDI` handle in-range values with zero fractional part.
Fractional inputs use compiler-rt's conversion toward zero so the
FPU rounding mode stays unchanged. Unsigned and 64-bit integer
conversions use software.

The compiler emits the binary32 add command and readback directly
for same-sign normal inputs in the helper's safe range. Other inputs
call the software helper. The sequence reserves the same FPU registers
as the add helper, and the compiler keeps the commands together.
Use the hidden `-mllvm -tms34082-inline-add=false` switch to exercise
the out-of-line path. The `fpu-inline-add.test` fixture compares both
paths at `-O0` and `-O2`.

### TMS34082 dot product benchmark

The compiler keeps the rounded product of an adjacent, single-use
`float` multiply in RA1 for the following add. Both operations use
binary32 register format and their own rounding. The fast path uses
normal inputs with unbiased exponents from -30 through 30 and requires
the accumulator and product signs to match. The fallback calls the
software multiply and add in their original operand order. RA1 stays
live only inside the instruction sequence.

The `fpu-dot64.test` fixture builds the same 64-element C kernel at
`-O2 -ffp-contract=off -fno-unroll-loops` with direct lowering and
with the helper path. It also checks the C++ kernel's instructions.
An eligible iteration transfers three input words and one result
word. The helper path transfers six words because it reads the
product back and sends it to the FPU again for the add.

| Static code measurement | Combined multiply and add | Helpers |
| --- | ---: | ---: |
| Kernel TI COFF `.text` bytes | 238 | 118 |
| Kernel instructions in disassembly | 90 | 47 |
| Linked benchmark TI COFF `.text` bytes | 1782 | 2852 |

1. Run `fpu-dot64.test` to produce the `.tmp.fpu.out`,
   `.tmp.paired.out` and `.tmp.helpers.out` images.
2. Run `.tmp.fpu.out` on a configured TMS34020/TMS34082. Check that
   RESULT is 42 at DONE. This checks the finite dot product, the
   separate-rounding case and the software fallback.
3. Run the paired and helper benchmark images with the same board
   configuration. Measure instructions, host/FPU word transfers and
   cycles between DOT_BEGIN and DOT_END, and check RESULT is 42 at
   DONE in both builds.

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
