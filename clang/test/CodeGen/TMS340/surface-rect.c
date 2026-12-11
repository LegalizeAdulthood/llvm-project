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

static unsigned framebuffer[5], source[3], mask_words[2], packed;

static unsigned short volatile *const control =
    (unsigned short volatile *)0xc00000b0u;
static unsigned short volatile *const psize =
    (unsigned short volatile *)0xc0000150u;

// IR-LABEL: define {{.*}} @draw_block(
// IR: call void @llvm.tms340.pixel.fill
// IR: call void @llvm.tms340.pixel.copy
// IR: call void @llvm.tms340.pixel.blit
// IR20: call void @llvm.tms340.graphics.sync
// COFF: FILL L
// COFF: PIXT *{{A[0-9]+}}, *{{A[0-9]+}}
// COFF: PIXBLT L, L
// COFF20: MWAIT
int draw_block(void) {
  tms340_surface dst = {(__UINTPTR_TYPE__)framebuffer, 64, 6, 2, 4};
  tms340_surface src = {(__UINTPTR_TYPE__)source, 32, 6, 2, 4};
  tms340_surface mask = {(__UINTPTR_TYPE__)mask_words, 32, 6, 2, 1};
  tms340_rect whole = {0, 0, 6, 2};
  tms340_rect fill_clip = {1, -1, 5, 1};
  tms340_rect copy_clip = {1, 1, 6, 2};
  tms340_point origin = {0, 0};
  framebuffer[0] = framebuffer[2] = 0x11111111u;
  framebuffer[1] = framebuffer[3] = framebuffer[4] = 0xfeedcafeu;
  source[0] = 0x76543210u;
  source[1] = 0x0a760432u;
  source[2] = 0xabcdef01u;
  mask_words[0] = 0;
  mask_words[1] = 0x2du;
  *psize = 8;
  *control = 0x20;
  __tms340_graphics_sync();

  tms340_surface_fill_rect(&dst, whole, 0x2a, TMS340_REPLACE, &fill_clip);
  if (framebuffer[0] != 0x111aaaa1u || framebuffer[2] != 0x11111111u)
    return 1;
  tms340_surface_blit_rect(&dst, origin, &src, whole, &mask,
                           TMS340_TRANSPARENT_ZERO, &copy_clip);
  // The clip excludes x0. The mask selects x2, x3, and x5.
  // The source's zero x3 is transparent.
  if (framebuffer[2] != 0x11711411u)
    return 2;
  tms340_rect one = {4, 0, 5, 1};
  tms340_point top = {0, 0};
  tms340_surface_blit_rect(&dst, top, &src, one, 0, TMS340_REPLACE, 0);
  if (framebuffer[0] != 0x111aaaa4u || framebuffer[1] != 0xfeedcafeu ||
      framebuffer[3] != 0xfeedcafeu || framebuffer[4] != 0xfeedcafeu ||
      source[0] != 0x76543210u || source[1] != 0x0a760432u ||
      source[2] != 0xabcdef01u || mask_words[1] != 0x2du ||
      *psize != 8 || *control != 0x20)
    return 3;
  packed = 0x11111111u;
  tms340_surface short_pitch = {(__UINTPTR_TYPE__)&packed, 12, 2, 2, 4};
  tms340_rect both_rows = {0, 0, 2, 2};
  tms340_surface_fill_rect(&short_pitch, both_rows, 0xa, TMS340_REPLACE, 0);
  return packed == 0x111aa1aau ? 42 : 4;
}

int block_probe(void);

int answer(void) { return block_probe(); }


#ifdef __cplusplus
}
#endif
