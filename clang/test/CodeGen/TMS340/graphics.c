// REQUIRES: tms340-registered-target
// RUN: %clang --target=tms340-unknown-none -ffreestanding -O2 -S -emit-llvm %s -o %t.ll
// RUN: FileCheck %s --check-prefix=IR < %t.ll
// RUN: llc -mcpu=tms34010 -verify-machineinstrs %t.ll -o - | FileCheck %s --check-prefix=ASM
// RUN: %clang --target=tms340-unknown-none -ffreestanding -fsyntax-only -DTEST_BAD -Xclang -verify %s

#include <tms340_graphics.h>

typedef __UINTPTR_TYPE__ bit_address;

#ifdef TEST_BAD
void bad(void *ptr) {
  __builtin_tms340_put_pixel(ptr, 3); // expected-error {{incompatible pointer to integer conversion}}
  tms340_put_pixel(0); // expected-error {{too few arguments}}
// expected-note@tms340_graphics.h:* {{declared here}}
}
#else

#define CONTROL (*(volatile unsigned short *)(bit_address)0xc00000b0u)
#define PSIZE (*(volatile unsigned short *)(bit_address)0xc0000150u)
#define PMASKL (*(volatile unsigned short *)(bit_address)0xc0000160u)
#define PMASKH (*(volatile unsigned short *)(bit_address)0xc0000170u)

static volatile unsigned frame[4];
static volatile unsigned irq_seen;

// IR-LABEL: define {{.*}} void @plot(
// IR: call void @llvm.tms340.pixel.store(i32 %{{[^,]+}}, i32 %{{[^)]+}})
// IR: ret void
// ASM-LABEL: _plot:
// ASM-NOT: SETF
// ASM: PIXT {{A[0-9]+}}, *{{A[0-9]+}}
// ASM-NOT: SETF
// ASM: RETS
__attribute__((noinline)) void plot(bit_address address, unsigned color) {
  tms340_put_pixel(address, color);
}

__attribute__((interrupt)) void gfxirq(void) {
  // B4 is reserved from allocation and restored by the interrupt frame.
  __asm__ volatile("MOVI 0,B4,W");
  tms340_put_pixel((bit_address)&frame[1] + 28, 0xb);
  ++irq_seen;
}

__attribute__((noinline)) static int draw_after_interrupt(bit_address address,
                                                         unsigned color) {
  unsigned before, after;
  __asm__ volatile("SETF 7, 1, 0\n\tTRAP 1\n\tGETST %0"
                   : "=r"(before)
                   :
                   : "memory");
  tms340_put_pixel(address, color);
  __asm__ volatile("GETST %0" : "=r"(after) : : "memory");
  return (before & 63) == 39 && (after & 63) == 39;
}

int draw(void) {
  frame[0] = 0x11223344u;
  frame[1] = 0x76543210u;
  frame[2] = 0x89abcdefu;
  frame[3] = 0x55667788u;
  irq_seen = 0;

  CONTROL = 0;
  PMASKL = 0;
#ifdef __TMS34020__
  PMASKH = 0;
#endif
  PSIZE = 4;

  bit_address address = (bit_address)&frame[1];
  plot(address, 6);
  if (!draw_after_interrupt(address + 4, 0xad) || irq_seen != 1 ||
      frame[1] != 0xb65432d6u)
    return 0;

  CONTROL = 0x20;
  tms340_put_pixel(address + 4, 0);
  if (frame[1] != 0xb65432d6u)
    return 0;

  CONTROL = 0;
  PSIZE = 8;
  tms340_put_pixel(address + 16, 0x5a);

  return frame[0] == 0x11223344u && frame[1] == 0xb65a32d6u &&
                 frame[2] == 0x89abcdefu && frame[3] == 0x55667788u
             ? 42
             : 0;
}

int gfxprobe(void);

int answer(void) { return gfxprobe(); }
#endif
