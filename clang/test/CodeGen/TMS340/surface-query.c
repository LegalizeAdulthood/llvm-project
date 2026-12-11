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

static volatile unsigned pixels[4];
static volatile unsigned short *const psize =
    (volatile unsigned short *)0xc0000150u;
static volatile unsigned short *const control =
    (volatile unsigned short *)0xc00000b0u;

// The runtime tests use the same fixture with variable points and counts.
// IR-LABEL: define {{.*}} @scan(
// IR-NOT: @llvm.tms340.pixel.store
// IR20: call void @llvm.tms340.graphics.sync
// IR: @llvm.tms340.pixel.load
// IR-NOT: @llvm.tms340.pixel.store
// IR20: call void @llvm.tms340.graphics.sync
// IR: ret
// COFF20: MWAIT
// COFF: PIXT *{{A[0-9]+}}, {{A[0-9]+}}
// COFF20: MWAIT
__attribute__((noinline))
int scan(const tms340_surface *s, short x, unsigned count, unsigned value) {
  const tms340_point start = {x, 1};
  tms340_pixel_match match = tms340_find_pixel(s, start, count, value);
  return match.found ? (int)match.offset : -1;
}

static volatile short clip_left;

int answer(void) {
  const tms340_rect first = {-3, 0, 6, 7};
  clip_left = 2;
  const tms340_rect second = {clip_left, -4, 9, 3};
  clip_left = 6;
  const tms340_rect adjacent = {clip_left, 0, 9, 4};
  tms340_rect overlap = tms340_clip_rect(first, second);
  tms340_rect empty = tms340_clip_rect(first, adjacent);
  if (overlap.x0 != 2 || overlap.y0 != 0 || overlap.x1 != 6 ||
      overlap.y1 != 3 || empty.x0 || empty.y0 || empty.x1 || empty.y1)
    return 1;

  pixels[0] = 0x12345678u;
  pixels[1] = 0x87654321u;
  pixels[2] = 0x66545001u;
  pixels[3] = 0xffffffffu;
  // Use runtime stores because this fixture enters directly at START.
  tms340_surface surface;
  surface.origin = (__UINTPTR_TYPE__)pixels;
  surface.pitch = 64;
  surface.width = 6;
  surface.height = 2;
  surface.pixel_bits = 4;
  *psize = 8;
  *control = 0x20;
  __tms340_graphics_sync();

  // x3 and x5 each hold 5. The search clamps at x6 and skips padding.
  if (scan(&surface, 1, 0, 0) != -1)
    return 2;
  if (scan(&surface, 1, 5, 0x15) != 2)
    return 3;
  if (scan(&surface, 5, 1, 5) != 0)
    return 4;
  if (scan(&surface, 1, 100, 6) != -1)
    return 5;
  if (scan(&surface, -1, 20, 6) != -1)
    return 6;
  return pixels[0] == 0x12345678u && pixels[1] == 0x87654321u &&
                 pixels[2] == 0x66545001u && pixels[3] == 0xffffffffu &&
                 *psize == 8 && *control == 0x20
             ? 42
             : 7;
}

#ifdef __cplusplus
}
#endif
