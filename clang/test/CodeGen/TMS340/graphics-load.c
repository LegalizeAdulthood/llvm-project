// REQUIRES: tms340-registered-target
// RUN: %clang --target=tms340 -mcpu=tms34010 -O2 -S -emit-llvm %s -o - | FileCheck %s --check-prefix=IR
// RUN: %clang --target=tms340 -mcpu=tms34020 -O2 -S -emit-llvm -x c++ %s -o - | FileCheck %s --check-prefix=IR
// RUN: %clang --target=tms340 -mcpu=tms34010 -O2 -c %s -o %t.10.obj
// RUN: %clang --target=tms340 -mcpu=tms34020 -O2 -x c++ -c %s -o %t.20.obj
// RUN: %python %S/../../../../llvm/test/MC/TMS340/Inputs/print-ti-coff.py --section-hex=.text %t.10.obj | llvm-mc -triple=tms340 -mcpu=tms34010 -disassemble --hex | FileCheck %s --check-prefix=COFF
// RUN: %python %S/../../../../llvm/test/MC/TMS340/Inputs/print-ti-coff.py --section-hex=.text %t.20.obj | llvm-mc -triple=tms340 -mcpu=tms34020 -disassemble --hex | FileCheck %s --check-prefix=COFF

#include <tms340_graphics.h>

typedef __UINTPTR_TYPE__ bit_address;
#define PSIZE (*(volatile unsigned short *)(bit_address)0xc0000150u)

#ifdef __cplusplus
extern "C" {
#endif

// IR-LABEL: define {{.*}} @load_pixel(
// IR:       store volatile i16 4,
// IR:       call {{(noundef )?}}i32 @llvm.tms340.pixel.load
// IR:       store volatile i16 8,
// IR:       call {{(noundef )?}}i32 @llvm.tms340.pixel.load
// COFF:     PIXT *{{A[0-9]+}}, {{A[0-9]+}}
// COFF:     PIXT *{{A[0-9]+}}, {{A[0-9]+}}
__attribute__((noinline)) unsigned load_pixel(bit_address address) {
  PSIZE = 4;
  (void)tms340_get_pixel(address);
  PSIZE = 8;
  return tms340_get_pixel(address);
}

int answer(void) {
  unsigned packed = 0xfedcba98u;
  bit_address address = (bit_address)&packed;
  PSIZE = 4;
  if (tms340_get_pixel(address + 4) != 9 ||
      tms340_get_pixel(address + 20) != 13)
    return 0;
  return load_pixel(address + 24) == 0xfe ? 42 : 0;
}

#ifdef __cplusplus
}
#endif
