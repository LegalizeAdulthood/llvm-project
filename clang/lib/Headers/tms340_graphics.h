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

/* Surface coordinates use signed 16-bit components. Rectangles are half-open.
 * The origin and pitch are in bits. Width and height are nonnegative.
 * Pixel widths are 1, 2, 4, 8, 16, or 32 bits. The origin and pitch must be
 * pixel-aligned, the pitch must cover a row, and all addressed pixels must
 * lie in the backing storage without wrapping the address space.
 */
typedef struct {
  __UINTPTR_TYPE__ origin;
  unsigned int pitch;
  short width, height;
  unsigned int pixel_bits;
} tms340_surface;

typedef struct {
  short x, y;
} tms340_point;

typedef struct {
  short x0, y0, x1, y1;
} tms340_rect;

typedef enum { TMS340_REPLACE, TMS340_TRANSPARENT_ZERO } tms340_write_mode;

#define __TMS340_GRAPHICS_INLINE                                               \
  static __inline__ __attribute__((__always_inline__, __nodebug__))

#define __TMS340_CONTROL (*(volatile unsigned short *)0xc00000b0u)
#define __TMS340_PSIZE (*(volatile unsigned short *)0xc0000150u)
#define __TMS340_PMASKL (*(volatile unsigned short *)0xc0000160u)
#ifdef __TMS34020__
#define __TMS340_PMASKH (*(volatile unsigned short *)0xc0000170u)
#endif

typedef struct {
  unsigned short control, psize, pmaskl;
#ifdef __TMS34020__
  unsigned short pmaskh;
#endif
} __tms340_graphics_state;

__TMS340_GRAPHICS_INLINE void __tms340_graphics_sync(void) {
#ifdef __TMS34020__
  __builtin_tms340_graphics_sync();
#endif
}

__TMS340_GRAPHICS_INLINE __tms340_graphics_state
__tms340_begin_graphics(unsigned int __bits, tms340_write_mode __mode) {
  __tms340_graphics_state __saved = {__TMS340_CONTROL, __TMS340_PSIZE,
                                     __TMS340_PMASKL
#ifdef __TMS34020__
                                     ,
                                     __TMS340_PMASKH
#endif
  };
  unsigned int __control = __saved.control & ~0x7fe0u;
#ifdef __TMS34020__
  __control &= ~7u;
  __TMS340_PMASKH = 0;
#endif
  __TMS340_PSIZE = (unsigned short)__bits;
  __TMS340_PMASKL = 0;
  __TMS340_CONTROL =
      (unsigned short)(__control |
                       (__mode == TMS340_TRANSPARENT_ZERO ? 32 : 0));
  __tms340_graphics_sync();
  return __saved;
}

__TMS340_GRAPHICS_INLINE void
__tms340_end_graphics(__tms340_graphics_state __saved) {
  __TMS340_PSIZE = __saved.psize;
  __TMS340_PMASKL = __saved.pmaskl;
#ifdef __TMS34020__
  __TMS340_PMASKH = __saved.pmaskh;
#endif
  __TMS340_CONTROL = __saved.control;
  __tms340_graphics_sync();
}

__TMS340_GRAPHICS_INLINE int __tms340_visible(const tms340_surface *__surface,
                                              tms340_point __point,
                                              const tms340_rect *__clip) {
  return __point.x >= 0 && __point.x < __surface->width && __point.y >= 0 &&
         __point.y < __surface->height &&
         (!__clip || (__point.x >= __clip->x0 && __point.x < __clip->x1 &&
                      __point.y >= __clip->y0 && __point.y < __clip->y1));
}

__TMS340_GRAPHICS_INLINE __UINTPTR_TYPE__
__tms340_surface_address(const tms340_surface *__surface, int __x, int __y) {
  return __surface->origin + (unsigned int)__y * __surface->pitch +
         (unsigned int)__x * __surface->pixel_bits;
}

__TMS340_GRAPHICS_INLINE unsigned int
__tms340_pixel_value(unsigned int __value, unsigned int __bits) {
  return __value & (~0u >> (32 - __bits));
}

/* An out-of-bounds load returns zero. A store or copy outside the
 * destination or its optional clip does nothing, as does a copy from an
 * out-of-bounds source. A copy requires the same pixel width on both surfaces.
 * Transparent mode skips a zero pixel. These operations restore graphics I/O
 * state. Interrupt handlers that draw must preserve the interrupted state.
 */
__TMS340_GRAPHICS_INLINE unsigned int
tms340_surface_load_pixel(const tms340_surface *__surface,
                          tms340_point __point) {
  if (!__tms340_visible(__surface, __point, 0))
    return 0;
  __UINTPTR_TYPE__ __address =
      __tms340_surface_address(__surface, __point.x, __point.y);
#ifdef __TMS34010__
  if (__surface->pixel_bits == 32)
    return __builtin_tms340_read_bits(__address, 32);
#endif
  __tms340_graphics_state __state =
      __tms340_begin_graphics(__surface->pixel_bits, TMS340_REPLACE);
  unsigned int __pixel = tms340_get_pixel(__address);
  __tms340_end_graphics(__state);
  return __pixel;
}

__TMS340_GRAPHICS_INLINE void tms340_surface_store_pixel(
    const tms340_surface *__surface, tms340_point __point, unsigned int __pixel,
    tms340_write_mode __mode, const tms340_rect *__clip) {
  if (!__tms340_visible(__surface, __point, __clip))
    return;
  __UINTPTR_TYPE__ __address =
      __tms340_surface_address(__surface, __point.x, __point.y);
#ifdef __TMS34010__
  if (__surface->pixel_bits == 32) {
    if (__mode == TMS340_REPLACE || __pixel != 0)
      __builtin_tms340_write_bits(__address, 32, __pixel);
    return;
  }
#endif
  __tms340_graphics_state __state =
      __tms340_begin_graphics(__surface->pixel_bits, __mode);
  tms340_put_pixel(__address,
                   __tms340_pixel_value(__pixel, __surface->pixel_bits));
  __tms340_end_graphics(__state);
}

__TMS340_GRAPHICS_INLINE void
tms340_surface_copy_pixel(const tms340_surface *__destination,
                          tms340_point __to, const tms340_surface *__source,
                          tms340_point __from, tms340_write_mode __mode,
                          const tms340_rect *__clip) {
  if (!__tms340_visible(__destination, __to, __clip) ||
      !__tms340_visible(__source, __from, 0))
    return;
  __UINTPTR_TYPE__ __dst =
      __tms340_surface_address(__destination, __to.x, __to.y);
  __UINTPTR_TYPE__ __src =
      __tms340_surface_address(__source, __from.x, __from.y);
#ifdef __TMS34010__
  if (__destination->pixel_bits == 32) {
    unsigned int __pixel = __builtin_tms340_read_bits(__src, 32);
    if (__mode == TMS340_REPLACE || __pixel != 0)
      __builtin_tms340_write_bits(__dst, 32, __pixel);
    return;
  }
#endif
  __tms340_graphics_state __state =
      __tms340_begin_graphics(__destination->pixel_bits, __mode);
  tms340_copy_pixel(__dst, __src);
  __tms340_end_graphics(__state);
}

#undef __TMS340_GRAPHICS_INLINE
#undef __TMS340_CONTROL
#undef __TMS340_PSIZE
#undef __TMS340_PMASKL
#undef __TMS340_PMASKH

#endif
