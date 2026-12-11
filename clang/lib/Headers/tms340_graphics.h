/*===---- tms340_graphics.h - TMS340 pixel operations -----------------------===
 *
 * Part of the LLVM Project, under the Apache License v2.0 with LLVM Exceptions.
 * See https://llvm.org/LICENSE.txt for license information.
 * SPDX-License-Identifier: Apache-2.0 WITH LLVM-exception
 *
 *===-----------------------------------------------------------------------===
 */

#ifndef __TMS340_GRAPHICS_H
#define __TMS340_GRAPHICS_H

#ifndef __TMS340__
#error "tms340_graphics.h requires a TMS340 target"
#endif

/* Read one pixel at a native bit address aligned to the current PSIZE.
 * The result is zero-extended to unsigned int.
 */
static __inline__ __attribute__((__always_inline__, __nodebug__)) unsigned int
tms340_get_pixel(__UINTPTR_TYPE__ __bit_address) {
  return __builtin_tms340_get_pixel(__bit_address);
}

/* Store one pixel using the current PSIZE, CONTROL, and PMASK settings.
 * The native bit address must be aligned to the configured pixel size.
 */
static __inline__ __attribute__((__always_inline__, __nodebug__)) void
tms340_put_pixel(__UINTPTR_TYPE__ __bit_address, unsigned int __pixel) {
  __builtin_tms340_put_pixel(__bit_address, __pixel);
}

/* Copy one pixel between native bit addresses aligned to PSIZE.
 * CONTROL selects raster processing and transparency; PMASK protects planes.
 */
static __inline__ __attribute__((__always_inline__, __nodebug__)) void
tms340_copy_pixel(__UINTPTR_TYPE__ __destination, __UINTPTR_TYPE__ __source) {
  __builtin_tms340_copy_pixel(__destination, __source);
}

/* Fill a linear rectangle with a pixel replicated throughout color.
 * Width and height are 1 to 32767 pixels. Pitch is a positive bit count,
 * at least the row width in bits and at most 0x7fffffff. Address and pitch
 * must be multiples of PSIZE. Use replace mode with transparency and
 * windowing disabled, forward traversal, and PMASK cleared.
 */
static __inline__ __attribute__((__always_inline__, __nodebug__)) void
tms340_fill_rect(__UINTPTR_TYPE__ __destination, unsigned int __pitch,
                 unsigned int __width, unsigned int __height,
                 unsigned int __color) {
  __builtin_tms340_fill_rect(__destination, __pitch, (__height << 16) | __width,
                             __color);
}

/* Copy between non-overlapping linear rectangles. The dimensions, alignment,
 * and graphics state have the same requirements as tms340_fill_rect. Each
 * pitch is in bits and must cover a complete row.
 */
static __inline__ __attribute__((__always_inline__, __nodebug__)) void
tms340_blit_rect(__UINTPTR_TYPE__ __destination,
                 unsigned int __destination_pitch, __UINTPTR_TYPE__ __source,
                 unsigned int __source_pitch, unsigned int __width,
                 unsigned int __height) {
  __builtin_tms340_blit_rect(__source, __source_pitch, __destination,
                             __destination_pitch, (__height << 16) | __width);
}

#endif
