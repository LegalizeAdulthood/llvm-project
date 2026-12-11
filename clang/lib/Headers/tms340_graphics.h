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

#endif
