// REQUIRES: tms340-registered-target
// RUN: %clang --target=tms340 -mcpu=tms34010 -O2 -S -emit-llvm %s -o - | FileCheck %s --check-prefix=IR
// RUN: %clang --target=tms340 -mcpu=tms34020 -O2 -S -emit-llvm -x c++ %s -o - | FileCheck %s --check-prefix=IR
// RUN: %clang --target=tms340 -mcpu=tms34010 -O2 -c %s -o %t.10.obj
// RUN: %clang --target=tms340 -mcpu=tms34020 -O2 -x c++ -c %s -o %t.20.obj
// RUN: %python %S/../../../../llvm/test/MC/TMS340/Inputs/print-ti-coff.py --section-hex=.text %t.10.obj | llvm-mc -triple=tms340 -mcpu=tms34010 -disassemble --hex | FileCheck %s --check-prefix=COFF
// RUN: %python %S/../../../../llvm/test/MC/TMS340/Inputs/print-ti-coff.py --section-hex=.text %t.20.obj | llvm-mc -triple=tms340 -mcpu=tms34020 -disassemble --hex | FileCheck %s --check-prefix=COFF
// RUN: %clang --target=tms340 -mcpu=tms34010 -O2 -mllvm -stop-after=post-ra-pseudos -S %s -o - | FileCheck %s --check-prefix=MIR
// RUN: %clang --target=tms340 -mcpu=tms34020 -O2 -mllvm -stop-after=post-ra-pseudos -S %s -o - | FileCheck %s --check-prefix=MIR

#include <tms340_graphics.h>

typedef __UINTPTR_TYPE__ bit_address;

#define CONTROL (*(volatile unsigned short *)(bit_address)0xc00000b0u)
#define PSIZE (*(volatile unsigned short *)(bit_address)0xc0000150u)
#define PMASKL (*(volatile unsigned short *)(bit_address)0xc0000160u)
#define PMASKH (*(volatile unsigned short *)(bit_address)0xc0000170u)

#ifdef __cplusplus
extern "C" {
#endif

// MIR-LABEL: name: blit_rectangle
// MIR: $b15 = MMTM $b15, {{[0-9]+}}, implicit $b0, implicit $b1, implicit $b2, implicit $b3, implicit $b7, implicit $b10, implicit $b11, implicit $b12, implicit $b13, implicit $b14
// MIR: PIXBLTLL implicit-def $b0, implicit-def $b1, implicit-def $b2, implicit-def $b10, implicit-def $b11, implicit-def $b12, implicit-def $b13, implicit-def $b14, implicit $b0, implicit $b1, implicit $b2, implicit $b3, implicit $b7
// MIR-NEXT: $b15 = MMFM $b15, {{[0-9]+}}, implicit-def $b0, implicit-def $b1, implicit-def $b2, implicit-def $b3, implicit-def $b7, implicit-def $b10, implicit-def $b11, implicit-def $b12, implicit-def $b13, implicit-def $b14
// IR-LABEL: define {{.*}} @blit_rectangle(
// IR:       call void @llvm.tms340.pixel.blit
// COFF: MMTM {{(SP|B15)}}, B0, B1, B2, B3, B7, B10, B11, B12, B13, B14
// COFF: MOVE {{A[0-9]+}}, B0
// COFF: MOVE {{A[0-9]+}}, B1
// COFF: MOVE {{A[0-9]+}}, B2
// COFF: MOVE {{A[0-9]+}}, B3
// COFF: MOVE {{A[0-9]+}}, B7
// COFF-NEXT: PIXBLT L, L
// COFF-NEXT: MMFM {{(SP|B15)}}, B0, B1, B2, B3, B7, B10, B11, B12, B13, B14
__attribute__((noinline)) void blit_rectangle(bit_address dst, unsigned dpitch,
                                              bit_address src, unsigned spitch,
                                              unsigned width, unsigned height) {
  tms340_blit_rect(dst, dpitch, src, spitch, width, height);
}

int draw_block(void) {
  static const unsigned before[6] = {0x76543210u, 0x11112222u, 0x33334444u,
                                     0xfedcba98u, 0x55556666u, 0x77778888u};
  const unsigned padding = 0xaaaaaaaau;
  volatile unsigned source[6];
  volatile unsigned destination[5];

  for (unsigned i = 0; i != 6; ++i)
    source[i] = before[i];
  for (unsigned i = 0; i != 5; ++i)
    destination[i] = padding;

  CONTROL = 0;
  PSIZE = 4;
  PMASKL = 0;
#ifdef __TMS34020__
  PMASKH = 0;
#endif
  blit_rectangle((bit_address)destination + 8, 64,
                 (bit_address)source + 4, 96, 3, 2);

  for (unsigned i = 0; i != 6; ++i)
    if (source[i] != before[i])
      return 0;

  // The source columns occupy bits 4..15 and the destination bits 8..19.
  const unsigned mask = 0xfffu << 8;
  const unsigned row0 = (padding & ~mask) | ((before[0] << 4) & mask);
  const unsigned row1 = (padding & ~mask) | ((before[3] << 4) & mask);
  return destination[0] == row0 && destination[1] == padding &&
                 destination[2] == row1 && destination[3] == padding &&
                 destination[4] == padding
             ? 42
             : 0;
}

int block_probe(void);

int answer(void) { return block_probe(); }

#ifdef __cplusplus
}
#endif
