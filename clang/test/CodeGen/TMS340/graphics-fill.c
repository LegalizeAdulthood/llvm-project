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


// MIR-LABEL: name: fill_rectangle
// MIR: $b15 = MMTM $b15, {{[0-9]+}}, implicit $b2, implicit $b3, implicit $b7, implicit $b9, implicit $b10, implicit $b11, implicit $b12, implicit $b13, implicit $b14
// MIR: FILLL implicit-def $b2, implicit-def $b10, implicit-def $b11, implicit-def $b12, implicit-def $b13, implicit-def $b14, implicit $b2, implicit $b3, implicit $b7, implicit $b9
// MIR-NEXT: $b15 = MMFM $b15, {{[0-9]+}}, implicit-def $b2, implicit-def $b3, implicit-def $b7, implicit-def $b9, implicit-def $b10, implicit-def $b11, implicit-def $b12, implicit-def $b13, implicit-def $b14
// IR-LABEL: define {{.*}} @fill_rectangle(
// IR:       call void @llvm.tms340.pixel.fill
// COFF:     MMTM {{(SP|B15)}}, B2, B3, B7, B9, B10, B11, B12, B13, B14
// COFF:     MOVE {{A[0-9]+}}, B2
// COFF:     MOVE {{A[0-9]+}}, B3
// COFF:     MOVE {{A[0-9]+}}, B7
// COFF:     MOVE {{A[0-9]+}}, B9
// COFF-NEXT: FILL L
// COFF-NEXT: MMFM {{(SP|B15)}}, B2, B3, B7, B9, B10, B11, B12, B13, B14
__attribute__((noinline)) void fill_rectangle(bit_address dst, unsigned pitch,
                                              unsigned width, unsigned height,
                                              unsigned color) {
  tms340_fill_rect(dst, pitch, width, height, color);
}

int draw_block(void) {
  volatile unsigned frame[5];
  for (unsigned i = 0; i != 5; ++i)
    frame[i] = 0xaaaaaaaau;
  CONTROL = 0;
  PSIZE = 4;
  PMASKL = 0;
#ifdef __TMS34020__
  PMASKH = 0;
#endif
  fill_rectangle((bit_address)frame + 4, 64, 3, 2, 0x55555555u);
  return frame[0] == 0xaaaa555au && frame[1] == 0xaaaaaaaau &&
                 frame[2] == 0xaaaa555au && frame[3] == 0xaaaaaaaau &&
                 frame[4] == 0xaaaaaaaau
             ? 42
             : 0;
}

int block_probe(void);

int answer(void) { return block_probe(); }

#ifdef __cplusplus
}
#endif
