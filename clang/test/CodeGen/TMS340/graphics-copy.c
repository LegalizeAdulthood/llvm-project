// REQUIRES: tms340-registered-target
// RUN: %clang --target=tms340 -mcpu=tms34010 -O2 -S -emit-llvm %s -o - | FileCheck %s --check-prefix=IR
// RUN: %clang --target=tms340 -mcpu=tms34020 -O2 -S -emit-llvm -x c++ %s -o - | FileCheck %s --check-prefix=IR
// RUN: %clang --target=tms340 -mcpu=tms34010 -O2 -c %s -o %t.10.obj
// RUN: %clang --target=tms340 -mcpu=tms34020 -O2 -x c++ -c %s -o %t.20.obj
// RUN: %python %S/../../../../llvm/test/MC/TMS340/Inputs/print-ti-coff.py --section-hex=.text %t.10.obj | llvm-mc -triple=tms340 -mcpu=tms34010 -disassemble --hex | FileCheck %s --check-prefix=COFF
// RUN: %python %S/../../../../llvm/test/MC/TMS340/Inputs/print-ti-coff.py --section-hex=.text %t.20.obj | llvm-mc -triple=tms340 -mcpu=tms34020 -disassemble --hex | FileCheck %s --check-prefix=COFF

#include <tms340_graphics.h>

typedef __UINTPTR_TYPE__ bit_address;

#define CONTROL (*(volatile unsigned short *)(bit_address)0xc00000b0u)
#define PSIZE (*(volatile unsigned short *)(bit_address)0xc0000150u)
#define PMASKL (*(volatile unsigned short *)(bit_address)0xc0000160u)
#define PMASKH (*(volatile unsigned short *)(bit_address)0xc0000170u)

#ifdef __cplusplus
extern "C" {
#endif


// IR-LABEL: define {{.*}} @copy_pixel(
// IR:       call void @llvm.tms340.pixel.copy
// COFF:     PIXT *{{A[0-9]+}}, *{{A[0-9]+}}
__attribute__((noinline)) void copy_pixel(bit_address destination,
                                          bit_address source) {
  tms340_copy_pixel(destination, source);
}

int answer(void) {
  volatile unsigned source = 0x87654321u;
  volatile unsigned destination = 0xabcdef01u;
  CONTROL = 0;
  PSIZE = 4;
  PMASKL = 0;
#ifdef __TMS34020__
  PMASKH = 0;
#endif
  copy_pixel((bit_address)&destination + 12, (bit_address)&source + 24);
  return source == 0x87654321u && destination == 0xabcd7f01u ? 42 : 0;
}

#ifdef __cplusplus
}
#endif
