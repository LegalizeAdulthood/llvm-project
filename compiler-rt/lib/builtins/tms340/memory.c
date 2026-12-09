//===-- memory.c - TMS340 byte operations ---------------------------------===//
//
// Part of the LLVM Project, under the Apache License v2.0 with LLVM Exceptions.
// See https://llvm.org/LICENSE.txt for license information.
// SPDX-License-Identifier: Apache-2.0 WITH LLVM-exception
//
//===----------------------------------------------------------------------===//

#include <stddef.h>
#include <stdint.h>

// Keep each access byte-wide, including for volatile memory intrinsics lowered
// to these routines. Volatile also prevents folding the loops into libcalls.
static void copy_forward(volatile unsigned char *dst,
                         const volatile unsigned char *src, size_t count) {
  for (size_t i = 0; i < count; ++i)
    dst[i] = src[i];
}

void *memcpy(void *restrict dst, const void *restrict src, size_t count) {
  copy_forward(dst, src, count);
  return dst;
}

void *memmove(void *dst, const void *src, size_t count) {
  volatile unsigned char *out = dst;
  const volatile unsigned char *in = src;
  if ((uintptr_t)dst < (uintptr_t)src) {
    copy_forward(out, in, count);
  } else {
    while (count) {
      --count;
      out[count] = in[count];
    }
  }
  return dst;
}

void *memset(void *dst, int value, size_t count) {
  volatile unsigned char *out = dst;
  for (size_t i = 0; i < count; ++i)
    out[i] = (unsigned char)value;
  return dst;
}
