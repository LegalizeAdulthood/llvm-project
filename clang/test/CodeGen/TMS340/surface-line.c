// REQUIRES: tms340-registered-target
// RUN: %clang --target=tms340 -mcpu=tms34010 -O2 -S -emit-llvm %s -o - | FileCheck %s --check-prefix=IR
// RUN: %clang --target=tms340 -mcpu=tms34020 -O2 -S -emit-llvm -x c++ %s -o - | FileCheck %s --check-prefixes=IR,IR20
// RUN: %clang --target=tms340 -mcpu=tms34010 -O2 -mllvm -verify-machineinstrs -c %s -o %t.10.obj
// RUN: %clang --target=tms340 -mcpu=tms34020 -O2 -mllvm -verify-machineinstrs -x c++ -c %s -o %t.20.obj
// RUN: %python %S/../../../../llvm/test/MC/TMS340/Inputs/print-ti-coff.py --section-hex=.text %t.10.obj | llvm-mc -triple=tms340 -mcpu=tms34010 -disassemble --hex | FileCheck %s --check-prefix=COFF
// RUN: %python %S/../../../../llvm/test/MC/TMS340/Inputs/print-ti-coff.py --section-hex=.text %t.20.obj | llvm-mc -triple=tms340 -mcpu=tms34020 -disassemble --hex | FileCheck %s --check-prefixes=COFF,COFF20

#include <tms340_graphics.h>

#ifdef __cplusplus
extern "C" {
#endif

static unsigned framebuffer[9];
static unsigned short volatile *const convdp =
    (unsigned short volatile *)0xc0000140u;

static int check_rows(unsigned row0, unsigned row1, unsigned row2,
                      unsigned row3) {
  return framebuffer[0] == row0 && framebuffer[2] == row1 &&
         framebuffer[4] == row2 && framebuffer[6] == row3 &&
         framebuffer[1] == 0x76543210u && framebuffer[3] == 0x76543210u &&
         framebuffer[5] == 0x76543210u && framebuffer[7] == 0x76543210u &&
         framebuffer[8] == 0xdecafbadu;
}

// IR: call void @llvm.tms340.pixel.line
// IR20: call void @llvm.tms340.graphics.sync
// COFF: MMTM {{(SP|B15)}}, B0, B2, B3, B4, B5, B6, B7, B8, B9, B10, B11, B12, B13, B14
// COFF: LINE 0
// COFF-NEXT: MMFM {{(SP|B15)}}, B0, B2, B3, B4, B5, B6, B7, B8, B9, B10, B11, B12, B13, B14
// COFF20: MWAIT
int draw_block(void) {
  const tms340_surface s = {(__UINTPTR_TYPE__)framebuffer, 64, 8, 4, 4};
  const tms340_point low = {1, 0}, high = {5, 2}, single = {7, 3};
  const tms340_point diagonal0 = {0, 0}, diagonal1 = {3, 3};
  const tms340_rect clip = {1, 1, 3, 3};
  framebuffer[0] = framebuffer[2] = framebuffer[4] = framebuffer[6] = 0;
  framebuffer[1] = framebuffer[3] = framebuffer[5] = framebuffer[7] =
      0x76543210u;
  framebuffer[8] = 0xdecafbadu;
  *convdp = 28;
  __tms340_graphics_sync();

  // In the forward direction the ties include (2,1) and (4,2).
  tms340_surface_draw_line(&s, low, high, 0xa, 0);
  if (!check_rows(0xa0, 0xaa00, 0xaa0000, 0))
    return 1;

  // Reverse ties include (4,1) and (2,0), leaving the forward pixels intact.
  tms340_surface_draw_line(&s, high, low, 0xb, 0);
  if (!check_rows(0xbb0, 0xbba00, 0xba0000, 0))
    return 2;

  tms340_surface_draw_line(&s, single, single, 8, 0);
  if (!check_rows(0xbb0, 0xbba00, 0xba0000, 0x80000000u))
    return 3;

  tms340_surface_draw_line(&s, diagonal0, diagonal1, 7, &clip);
  if (!check_rows(0xbb0, 0xbba70, 0xba0700, 0x80000000u) || *convdp != 28)
    return 4;
  return 42;
}

int block_probe(void);

int answer(void) { return block_probe(); }


#ifdef __cplusplus
}
#endif
