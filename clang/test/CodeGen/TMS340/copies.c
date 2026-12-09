// REQUIRES: tms340-registered-target
// RUN: %clang --target=tms340-unknown-none -ffreestanding -O2 -S -emit-llvm %s -o %t.ll
// RUN: FileCheck %s < %t.ll
// RUN: llc -verify-machineinstrs -filetype=obj %t.ll -o %t.obj

#include <stddef.h>

struct __attribute__((packed)) Packet {
  unsigned prefix : 19;
  int span : 13;
  unsigned tail : 16;
};

// The packet starts at byte one, so span covers bits 27 through 39.
struct __attribute__((packed, aligned(4))) Guarded {
  unsigned char before;
  struct Packet packet;
  unsigned char after;
};

struct __attribute__((packed)) Wide {
  unsigned prefix : 3;
  unsigned long long span : 40;
  unsigned tail : 5;
};

_Static_assert(sizeof(struct Packet) == 6, "");
_Static_assert(sizeof(struct Wide) == 6, "");
_Static_assert(_Alignof(struct Guarded) == 4, "");
_Static_assert(offsetof(struct Guarded, packet) == 1, "");

volatile int counter = 1;

void *memcpy(void *restrict dst, const void *restrict src, size_t count);
void *memmove(void *dst, const void *src, size_t count);
void *memset(void *dst, int value, size_t count);

// CHECK-LABEL: define{{.*}} @write_span(
// CHECK-NOT: load volatile
// CHECK: call void asm sideeffect "SETF 13, 0, 0{{.*}}MOVE $1, *$0, 0", "r,r,~{st},~{f0},~{memory}"
// CHECK-NOT: store volatile
// CHECK: ret i32
__attribute__((noinline)) int write_span(volatile struct Packet *p, int v) {
  return (p->span = v);
}

// CHECK-LABEL: define{{.*}} @read_span(
// CHECK-NOT: load volatile
// CHECK: call i32 asm sideeffect "SETF 13, 0, 0{{.*}}MOVE *$1, $0, 0", "=r,r,~{st},~{f0},~{memory}"
// CHECK: ret i32
__attribute__((noinline)) int read_span(volatile struct Packet *p) {
  return p->span;
}

// CHECK-LABEL: define{{.*}} @add_span(
// CHECK: call i32 asm sideeffect "SETF 13, 0, 0{{.*}}MOVE *$1, $0, 0"
// CHECK: call void asm sideeffect "SETF 13, 0, 0{{.*}}MOVE $1, *$0, 0"
// CHECK: ret i32
__attribute__((noinline)) int add_span(volatile struct Packet *p, int v) {
  return (p->span += v);
}

// CHECK-LABEL: define{{.*}} @write_wide(
// CHECK: call void asm sideeffect "SETF 32, 0, 0
// CHECK: call void asm sideeffect "SETF 8, 0, 0
// CHECK: ret void
__attribute__((noinline)) void write_wide(volatile struct Wide *p,
                                          unsigned long long v) {
  p->span = v;
}

// CHECK-LABEL: define{{.*}} @read_wide(
// CHECK: call i32 asm sideeffect "SETF 32, 0, 0
// CHECK: call i32 asm sideeffect "SETF 8, 0, 0
// CHECK: ret i64
__attribute__((noinline)) unsigned long long
read_wide(volatile struct Wide *p) {
  return p->span;
}

__attribute__((noinline)) void set_packed_span(struct Packet *p, int v) {
  p->span = v;
}

// CHECK-LABEL: define{{.*}} @copied_span(
// CHECK-NOT: alloca
// CHECK-NOT: call void @llvm.memcpy
// CHECK: ret i32
__attribute__((noinline)) int copied_span(const struct Packet *p) {
  struct Packet copy;
  __builtin_memcpy(&copy, p, sizeof(copy));
  copy.span += 4;
  return copy.span;
}

// CHECK-LABEL: define{{.*}} @move_bytes(
// CHECK: call void @llvm.memmove
__attribute__((noinline)) void move_bytes(void *dst, const void *src, size_t n) {
  __builtin_memmove(dst, src, n);
}

// CHECK-LABEL: define{{.*}} @copy_bytes(
// CHECK: call void @llvm.memcpy
__attribute__((noinline)) void copy_bytes(void *dst, const void *src, size_t n) {
  __builtin_memcpy(dst, src, n);
}

// CHECK-LABEL: define{{.*}} @fill_bytes(
// CHECK: call void @llvm.memset
__attribute__((noinline)) void fill_bytes(void *dst, int value, size_t n) {
  __builtin_memset(dst, value, n);
}

static int same_bytes(const void *a, const void *b, size_t len) {
  const unsigned char *left = a, *right = b;
  for (size_t i = 0; i < len; ++i)
    if (left[i] != right[i])
      return 0;
  return 1;
}

__attribute__((noinline)) static int packed_fields(void) {
  const unsigned char seed[] = {0x96, 0x3d, 0x55, 0xe1, 0x6a, 0xbd};
  const unsigned char first[] = {0x96, 0x3d, 0xfd, 0xf5, 0x6a, 0xbd};
  const unsigned char second[] = {0x96, 0x3d, 0x6d, 0xfd, 0x6a, 0xbd};
  const unsigned char third[] = {0x96, 0x3d, 0x8d, 0xfd, 0x6a, 0xbd};
  const unsigned char wide[] = {0x86, 0x90, 0xa1, 0xb2, 0x4b, 0xbc};
  struct Guarded src, dst;
  struct Wide large;
  __builtin_memcpy_inline(&src.packet, seed, sizeof(seed));
  dst.before = 0x5a;
  dst.after = 0xa5;
  dst.packet = src.packet;
  if (dst.packet.prefix != 343446 || dst.packet.span != -982 ||
      dst.packet.tail != 48490 || !same_bytes(&dst.packet, seed, sizeof(seed)))
    return 1;
  set_packed_span(&dst.packet, -321);
  if (!same_bytes(&dst.packet, first, sizeof(first)))
    return 2;
  if (write_span(&dst.packet, -83) != -83 || read_span(&dst.packet) != -83 ||
      copied_span(&dst.packet) != -79 ||
      !same_bytes(&dst.packet, second, sizeof(second)) ||
      add_span(&dst.packet, 4) != -79 ||
      !same_bytes(&dst.packet, third, sizeof(third)))
    return 3;
  __builtin_memset(&dst.packet, 0, sizeof(dst.packet));
  const unsigned char zero[sizeof(dst.packet)] = {0};
  if (!same_bytes(&dst.packet, zero, sizeof(zero)) || dst.before != 0x5a ||
      dst.after != 0xa5)
    return 4;

  __builtin_memcpy_inline(&large, seed, sizeof(seed));
  if (read_wide(&large) != 0xad5c2aa7b2ULL)
    return 5;
  write_wide(&large, 0x8976543210ULL);
  if (read_wide(&large) != 0x8976543210ULL ||
      !same_bytes(&large, wide, sizeof(wide)))
    return 6;
  return 0;
}

static unsigned char pattern(size_t i) { return (unsigned char)(3 * i + 17); }

__attribute__((noinline)) static int buffer_moves(void) {
  unsigned char src[80], dst[80];
  for (size_t i = 0; i < sizeof(src); ++i) {
    src[i] = pattern(i);
    dst[i] = 0x5a;
  }

  __builtin_memcpy_inline(dst + 1, src + 3, 1);
  __builtin_memcpy_inline(dst + 3, src + 5, 3);
  if (dst[0] != 0x5a || dst[1] != pattern(3) || dst[2] != 0x5a ||
      dst[3] != pattern(5) || dst[4] != pattern(6) || dst[5] != pattern(7) ||
      dst[6] != 0x5a)
    return 7;

  copy_bytes(dst + 7, src + 1, 67);
  for (size_t i = 7; i < sizeof(dst); ++i)
    if (dst[i] != (i < 74 ? pattern(i - 6) : 0x5a))
      return 8;
  if (dst[6] != 0x5a || memcpy(dst + 1, src + 1, 0) != dst + 1 ||
      dst[1] != pattern(3))
    return 9;

  move_bytes(src + 5, src + 1, 69);
  for (size_t i = 0; i < sizeof(src); ++i)
    if (src[i] != pattern(i >= 5 && i < 74 ? i - 4 : i))
      return 10;

  if (memmove(src + 1, src + 5, 69) != src + 1)
    return 11;
  if (memmove(src + 1, src + 1, 69) != src + 1 ||
      memmove(src + 5, src + 1, 0) != src + 5)
    return 12;
  for (size_t i = 0; i < sizeof(src); ++i)
    if (src[i] != pattern(i >= 70 && i < 74 ? i - 4 : i))
      return 13;

  fill_bytes(dst + 7, 0, 67);
  for (size_t i = 7; i < 74; ++i)
    if (dst[i] != 0)
      return 14;
  if (memset(dst + 7, 0x1a5, 67) != dst + 7 ||
      memset(dst + 7, 0, 0) != dst + 7)
    return 15;
  for (size_t i = 7; i < 74; ++i)
    if (dst[i] != 0xa5)
      return 16;
  return dst[6] == 0x5a && dst[74] == 0x5a ? 0 : 17;
}

int exercise(void) {
  int failed = packed_fields();
  if (!failed)
    failed = buffer_moves();
  counter = failed ? failed : 42;
  return counter;
}
