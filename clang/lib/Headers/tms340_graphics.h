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

__TMS340_GRAPHICS_INLINE tms340_rect
__tms340_surface_bounds(const tms340_surface *__surface) {
  tms340_rect __bounds = {0, 0, __surface->width, __surface->height};
  return __bounds;
}

__TMS340_GRAPHICS_INLINE int __tms340_max(int __a, int __b) {
  return __a > __b ? __a : __b;
}

__TMS340_GRAPHICS_INLINE int __tms340_min(int __a, int __b) {
  return __a < __b ? __a : __b;
}

__TMS340_GRAPHICS_INLINE tms340_rect __tms340_intersect(tms340_rect __a,
                                                        int __x0, int __y0,
                                                        int __x1, int __y1) {
  __x0 = __tms340_max(__a.x0, __x0);
  __y0 = __tms340_max(__a.y0, __y0);
  __x1 = __tms340_min(__a.x1, __x1);
  __y1 = __tms340_min(__a.y1, __y1);
  tms340_rect __result = {0, 0, 0, 0};
  if (__x0 < __x1 && __y0 < __y1) {
    __result.x0 = (short)__x0;
    __result.y0 = (short)__y0;
    __result.x1 = (short)__x1;
    __result.y1 = (short)__y1;
  }
  return __result;
}

__TMS340_GRAPHICS_INLINE tms340_rect __tms340_clip_surface(
    const tms340_surface *__surface, const tms340_rect *__clip) {
  tms340_rect __bounds = __tms340_surface_bounds(__surface);
  if (__clip)
    return __tms340_intersect(__bounds, __clip->x0, __clip->y0, __clip->x1,
                              __clip->y1);
  return __bounds;
}

__TMS340_GRAPHICS_INLINE int __tms340_native_pixels(unsigned int __bits) {
#ifdef __TMS34010__
  return __bits < 32;
#else
  return 1;
#endif
}

__TMS340_GRAPHICS_INLINE unsigned int
__tms340_replicate_pixel(unsigned int __color, unsigned int __bits) {
  unsigned int __word = __tms340_pixel_value(__color, __bits);
  for (unsigned int __shift = __bits; __shift < 32; __shift *= 2)
    __word |= __word << __shift;
  return __word;
}

__TMS340_GRAPHICS_INLINE int __tms340_block_pitch(unsigned int __pitch) {
  return (__pitch & 31u) == 0 && __pitch <= 0x7fffffffu;
}

/* Fill the intersection of the area, the surface, and the optional clip.
 * Color is truncated to the pixel width. Transparent zero leaves it intact.
 */
__TMS340_GRAPHICS_INLINE void
tms340_surface_fill_rect(const tms340_surface *__surface, tms340_rect __area,
                         unsigned int __color, tms340_write_mode __mode,
                         const tms340_rect *__clip) {
  tms340_rect __bounds = __tms340_clip_surface(__surface, __clip);
  __area =
      __tms340_intersect(__bounds, __area.x0, __area.y0, __area.x1, __area.y1);
  unsigned int __bits = __surface->pixel_bits;
  __color = __tms340_pixel_value(__color, __bits);
  if (__area.x0 == __area.x1 ||
      (__mode == TMS340_TRANSPARENT_ZERO && __color == 0))
    return;

  int __native = __tms340_native_pixels(__bits);
  __tms340_graphics_state __state;
  if (__native)
    __state = __tms340_begin_graphics(__bits, TMS340_REPLACE);
  if (__bits < 32 && __tms340_block_pitch(__surface->pitch)) {
    tms340_fill_rect(__tms340_surface_address(__surface, __area.x0, __area.y0),
                     __surface->pitch, __area.x1 - __area.x0,
                     __area.y1 - __area.y0,
                     __tms340_replicate_pixel(__color, __bits));
  } else {
    for (int __y = __area.y0; __y < __area.y1; ++__y) {
      __UINTPTR_TYPE__ __address =
          __tms340_surface_address(__surface, __area.x0, __y);
      for (int __x = __area.x0; __x < __area.x1; ++__x, __address += __bits) {
        if (__native)
          tms340_put_pixel(__address, __color);
        else
          __builtin_tms340_write_bits(__address, 32, __color);
      }
    }
  }
  if (__native)
    __tms340_end_graphics(__state);
}

/* Map the source rectangle's upper-left corner to the destination point.
 * Source and destination must have equal pixel widths and must not overlap.
 * Clip against both surfaces and the optional destination clip. A mask has
 * one bit per pixel at source coordinates and cannot overlap the destination.
 * Skip masked-out pixels and, in transparent mode, zero-valued pixels.
 */
__TMS340_GRAPHICS_INLINE void
tms340_surface_blit_rect(const tms340_surface *__destination, tms340_point __to,
                         const tms340_surface *__source, tms340_rect __from,
                         const tms340_surface *__mask, tms340_write_mode __mode,
                         const tms340_rect *__clip) {
  int __dx = __to.x - __from.x0;
  int __dy = __to.y - __from.y0;
  tms340_rect __dst = __tms340_clip_surface(__destination, __clip);
  tms340_rect __src =
      __tms340_intersect(__tms340_surface_bounds(__source), __from.x0,
                         __from.y0, __from.x1, __from.y1);
  __src = __tms340_intersect(__src, __dst.x0 - __dx, __dst.y0 - __dy,
                             __dst.x1 - __dx, __dst.y1 - __dy);
  if (__mask)
    __src = __tms340_intersect(__src, 0, 0, __mask->width, __mask->height);
  if (__src.x0 == __src.x1)
    return;

  unsigned int __bits = __source->pixel_bits;
  int __native = __tms340_native_pixels(__bits);
  __tms340_graphics_state __state;
  if (__native)
    __state = __tms340_begin_graphics(__bits, __mode);
  if (__bits < 32 && !__mask && __mode == TMS340_REPLACE &&
      __tms340_block_pitch(__source->pitch) &&
      __tms340_block_pitch(__destination->pitch)) {
    tms340_blit_rect(__tms340_surface_address(__destination, __src.x0 + __dx,
                                              __src.y0 + __dy),
                     __destination->pitch,
                     __tms340_surface_address(__source, __src.x0, __src.y0),
                     __source->pitch, __src.x1 - __src.x0, __src.y1 - __src.y0);
  } else {
    for (int __y = __src.y0; __y < __src.y1; ++__y) {
      __UINTPTR_TYPE__ __read =
          __tms340_surface_address(__source, __src.x0, __y);
      __UINTPTR_TYPE__ __write =
          __tms340_surface_address(__destination, __src.x0 + __dx, __y + __dy);
      for (int __x = __src.x0; __x < __src.x1; ++__x) {
        if (!__mask || __builtin_tms340_read_bits(
                           __tms340_surface_address(__mask, __x, __y), 1)) {
          if (__native) {
            tms340_copy_pixel(__write, __read);
          } else {
            unsigned int __pixel = __builtin_tms340_read_bits(__read, 32);
            if (__mode == TMS340_REPLACE || __pixel != 0)
              __builtin_tms340_write_bits(__write, 32, __pixel);
          }
        }
        __read += __bits;
        __write += __bits;
      }
    }
  }
  if (__native)
    __tms340_end_graphics(__state);
}

#define __TMS340_CONVDP (*(volatile unsigned short *)0xc0000140u)

__TMS340_GRAPHICS_INLINE unsigned int __tms340_pack_xy(int __x, int __y) {
  return ((unsigned int)(unsigned short)__y << 16) | (unsigned short)__x;
}

/* Draw a solid line including both endpoints. On a tie, step along both
 * axes toward the second endpoint. Clipping keeps the original line's phase.
 */
__TMS340_GRAPHICS_INLINE void
tms340_surface_draw_line(const tms340_surface *__surface, tms340_point __start,
                         tms340_point __end, unsigned int __color,
                         const tms340_rect *__clip) {
  tms340_rect __bounds = __tms340_clip_surface(__surface, __clip);
  if (__bounds.x0 == __bounds.x1 || __bounds.y0 == __bounds.y1 ||
      __tms340_max(__start.x, __end.x) < __bounds.x0 ||
      __tms340_min(__start.x, __end.x) >= __bounds.x1 ||
      __tms340_max(__start.y, __end.y) < __bounds.y0 ||
      __tms340_min(__start.y, __end.y) >= __bounds.y1)
    return;

  int __dx = __end.x - __start.x;
  int __dy = __end.y - __start.y;
  int __step_x = (__dx > 0) - (__dx < 0);
  int __step_y = (__dy > 0) - (__dy < 0);
  int __abs_x = __dx * __step_x;
  int __abs_y = __dy * __step_y;
  int __major = __tms340_max(__abs_x, __abs_y);
  int __minor = __tms340_min(__abs_x, __abs_y);
  int __straight_x = __abs_x >= __abs_y ? __step_x : 0;
  int __straight_y = __abs_x >= __abs_y ? 0 : __step_y;
  int __decision = 2 * __minor - __major;

  unsigned int __bits = __surface->pixel_bits;
  int __native = __tms340_native_pixels(__bits);
  __tms340_graphics_state __state;
  if (__native)
    __state = __tms340_begin_graphics(__bits, TMS340_REPLACE);

  unsigned int __pitch = __surface->pitch;
  if (__bits < 32 && __pitch >= 16 && __pitch <= 0x40000000u &&
      (__pitch & (__pitch - 1)) == 0 &&
      __tms340_visible(__surface, __start, &__bounds) &&
      __tms340_visible(__surface, __end, &__bounds)) {
    unsigned short __conv = __TMS340_CONVDP;
    unsigned int __shift = 31;
    for (unsigned int __p = __pitch; __p > 1; __p >>= 1)
      --__shift;
    __TMS340_CONVDP = (unsigned short)__shift;
    __tms340_graphics_sync();
    unsigned int __word = __tms340_replicate_pixel(__color, __bits);
    __builtin_tms340_draw_line(
        (unsigned int)__decision, __tms340_pack_xy(__start.x, __start.y),
        __pitch, __surface->origin, 0, 0, __tms340_pack_xy(__major, __minor),
        __word, __word, __major + 1, __tms340_pack_xy(__step_x, __step_y),
        __tms340_pack_xy(__straight_x, __straight_y), ~0u);
    __TMS340_CONVDP = __conv;
  } else {
    __color = __tms340_pixel_value(__color, __bits);
    int __x = __start.x;
    int __y = __start.y;
    for (int __i = 0; __i <= __major; ++__i) {
      if (__x >= __bounds.x0 && __x < __bounds.x1 && __y >= __bounds.y0 &&
          __y < __bounds.y1) {
        __UINTPTR_TYPE__ __addr = __tms340_surface_address(__surface, __x, __y);
        if (__native)
          tms340_put_pixel(__addr, __color);
        else
          __builtin_tms340_write_bits(__addr, 32, __color);
      }
      if (__decision >= 0) {
        __x += __step_x;
        __y += __step_y;
        __decision -= 2 * __major;
      } else {
        __x += __straight_x;
        __y += __straight_y;
      }
      __decision += 2 * __minor;
    }
  }
  if (__native)
    __tms340_end_graphics(__state);
}

#undef __TMS340_CONVDP

/* Return the intersection, or {0, 0, 0, 0} if it has no pixels. */
__TMS340_GRAPHICS_INLINE tms340_rect tms340_clip_rect(tms340_rect __area,
                                                      tms340_rect __clip) {
  return __tms340_intersect(__area, __clip.x0, __clip.y0, __clip.x1, __clip.y1);
}

typedef struct {
  unsigned int offset;
  int found;
} tms340_pixel_match;

/* Search up to count pixels to the right, starting at the given point.
 * The search ends at the row boundary. The first match has found = 1 and
 * a zero-based offset from the starting point. The search value is truncated
 * to the pixel width. A miss returns {0, 0}.
 */
__TMS340_GRAPHICS_INLINE tms340_pixel_match
tms340_find_pixel(const tms340_surface *__surface, tms340_point __start,
                  unsigned int __count, unsigned int __value) {
  tms340_pixel_match __result = {0, 0};
  if (__count == 0 || !__tms340_visible(__surface, __start, 0))
    return __result;
  unsigned int __remaining = (unsigned int)(__surface->width - __start.x);
  if (__count > __remaining)
    __count = __remaining;

  unsigned int __bits = __surface->pixel_bits;
  __value = __tms340_pixel_value(__value, __bits);
  __UINTPTR_TYPE__ __address =
      __tms340_surface_address(__surface, __start.x, __start.y);
  int __native = __tms340_native_pixels(__bits);
  __tms340_graphics_state __state;
  if (__native)
    __state = __tms340_begin_graphics(__bits, TMS340_REPLACE);
  for (unsigned int __i = 0; __i < __count; ++__i, __address += __bits) {
    unsigned int __current = __native
                                 ? tms340_get_pixel(__address)
                                 : __builtin_tms340_read_bits(__address, 32);
    if (__current == __value) {
      __result.offset = __i;
      __result.found = 1;
      break;
    }
  }
  if (__native)
    __tms340_end_graphics(__state);
  return __result;
}

#undef __TMS340_GRAPHICS_INLINE
#undef __TMS340_CONTROL
#undef __TMS340_PSIZE
#undef __TMS340_PMASKL
#undef __TMS340_PMASKH

#endif
