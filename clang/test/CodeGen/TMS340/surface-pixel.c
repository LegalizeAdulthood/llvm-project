// REQUIRES: tms340-registered-target
// RUN: %clang --target=tms340 -mcpu=tms34010 -O2 -S -emit-llvm %s -o - | FileCheck %s --check-prefix=IR
// RUN: %clang --target=tms340 -mcpu=tms34020 -O2 -S -emit-llvm -x c++ %s -o - | FileCheck %s --check-prefixes=IR,IR20
// RUN: %clang --target=tms340 -mcpu=tms34010 -O2 -c %s -o %t.10.obj
// RUN: %clang --target=tms340 -mcpu=tms34020 -O2 -x c++ -c %s -o %t.20.obj
// RUN: %python %S/../../../../llvm/test/MC/TMS340/Inputs/print-ti-coff.py --section-hex=.text %t.10.obj | llvm-mc -triple=tms340 -mcpu=tms34010 -disassemble --hex | FileCheck %s --check-prefix=COFF
// RUN: %python %S/../../../../llvm/test/MC/TMS340/Inputs/print-ti-coff.py --section-hex=.text %t.20.obj | llvm-mc -triple=tms340 -mcpu=tms34020 -disassemble --hex | FileCheck %s --check-prefixes=COFF,COFF20

#include <tms340_graphics.h>

#ifdef __cplusplus
extern "C" {
#endif

// IR-LABEL: define {{.*}} @answer(
// IR:       @llvm.tms340.pixel.copy
// IR:       @llvm.tms340.pixel.store
// IR-LABEL: define {{.*}} @{{.*}}at_xy{{[^ (]*}}(
// IR:       store volatile i16 4,
// IR20:     @llvm.tms340.graphics.sync
// IR:       @llvm.tms340.pixel.load
// IR:       store volatile i16
// IR20:     @llvm.tms340.graphics.sync
// COFF:     PIXT *{{A[0-9]+}}, *{{A[0-9]+}}
// COFF:     PIXT {{A[0-9]+}}, *{{A[0-9]+}}
// COFF20:   MWAIT
// COFF:     PIXT *{{A[0-9]+}}, {{A[0-9]+}}
// COFF20:   MWAIT
__attribute__((noinline)) static unsigned at_xy(unsigned address, short x) {
  tms340_surface s = {address, 64, 8, 2, 4};
  tms340_point p = {x, 1};
  return tms340_surface_load_pixel(&s, p);
}

static volatile unsigned src[3], dst[3];

int answer(void) {
  src[0] = 0x89abcdefu;
  src[1] = 0;
  src[2] = 0x76543210u;
  dst[0] = 0xaaaaaaaau;
  dst[1] = 0x13579bdfu;
  dst[2] = 0x11111111u;
  const tms340_surface s = {(unsigned)src, 64, 8, 2, 4};
  const tms340_surface d = {(unsigned)dst, 64, 8, 2, 4};
  const tms340_point from = {3, 1};
  const tms340_point to = {2, 1};
  const tms340_point zero = {0, 1};
  const tms340_rect clip = {2, 1, 4, 2};
  volatile unsigned short *psize = (volatile unsigned short *)0xc0000150u;
  volatile unsigned short *control = (volatile unsigned short *)0xc00000b0u;

  *psize = 4;
  __tms340_graphics_sync();
  if (tms340_get_pixel((unsigned)&src[2] + 12) != 3)
    return 1;
  *psize = 8;
  *control = 0x20;
  if (at_xy((unsigned)src, from.x) != 3)
    return 2;
  if (*psize != 8 || *control != 0x20)
    return 3;
  tms340_surface_copy_pixel(&d, to, &s, from, TMS340_REPLACE, &clip);
  tms340_surface_copy_pixel(&d, to, &s, zero, TMS340_TRANSPARENT_ZERO, &clip);
  tms340_surface_store_pixel(&d, from, 0x1du, TMS340_REPLACE, &clip);
  tms340_surface_store_pixel(&d, zero, 0xbu, TMS340_REPLACE, &clip);
  if (dst[2] != 0x1111d311u)
    return 4;
  return *psize == 8 && *control == 0x20 && src[2] == 0x76543210u &&
                 dst[0] == 0xaaaaaaaau && dst[1] == 0x13579bdfu
             ? 42
             : 5;
}

#ifdef __cplusplus
}
#endif
