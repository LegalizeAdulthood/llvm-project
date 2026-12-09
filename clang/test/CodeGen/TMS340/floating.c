// REQUIRES: tms340-registered-target
// RUN: %clang --target=tms340-unknown-none -ffreestanding -mllvm -verify-machineinstrs -O2 -S %S/Inputs/floating-callee.c -o - | FileCheck %s

#include "Inputs/floating.h"

volatile int counter = 1;
double (*volatile call_double)(double, double) = f64_add;

static unsigned bits32(float value) {
  union { float f; unsigned u; } bits = {value};
  return bits.u;
}

static unsigned long long bits64(double value) {
  union { double d; unsigned long long u; } bits = {value};
  return bits.u;
}

static float from_bits32(unsigned value) {
  union { unsigned u; float f; } bits = {value};
  return bits.f;
}

static double from_bits64(unsigned long long value) {
  union { unsigned long long u; double d; } bits = {value};
  return bits.d;
}

static int arithmetic(void) {
  if (bits32(f32_add(1.5f, 2.25f)) != 0x40700000 ||
      bits32(f32_sub(1.5f, 2.25f)) != 0xBF400000 ||
      bits32(f32_mul(-1.5f, 2.0f)) != 0xC0400000 ||
      bits32(f32_div(1.0f, 3.0f)) != 0x3EAAAAAB)
    return 0;
  if (bits64(call_double(1.5, 2.25)) != 0x400E000000000000ULL ||
      bits64(f64_sub(1.5, 2.25)) != 0xBFE8000000000000ULL ||
      bits64(f64_mul(-1.5, 2.0)) != 0xC008000000000000ULL ||
      bits64(f64_div(1.0, 3.0)) != 0x3FD5555555555555ULL)
    return 0;
  return 1;
}

static int ieee_edges(void) {
  float nan32 = from_bits32(0x7FC12345);
  double nan64 = from_bits64(0x7FF8000000000123ULL);
  float inf32 = from_bits32(0x7F800000);
  double inf64 = from_bits64(0x7FF0000000000000ULL);
  if (f32_compare(f32_add(nan32, 1), 1) != 66 ||
      f64_compare(f64_sub(1, nan64), 1) != 66 ||
      f32_compare(f32_div(0.0f, 0.0f), 1) != 66 ||
      f64_compare(f64_mul(inf64, 0), 1) != 66)
    return 0;
  if (f32_compare(-1, 1) != 14 || f64_compare(1, -1) != 50 ||
      f32_compare(-0.0f, 0.0f) != 41 || f64_compare(inf64, inf64) != 41 ||
      f32_compare(inf32, 1) != 50 || f64_compare(nan64, nan64) != 66)
    return 0;
  if (bits32(f32_div(-0.0f, 1)) != 0x80000000 ||
      bits64(f64_div(-0.0, 1)) != 0x8000000000000000ULL ||
      bits32(f32_div(1.0f, 0.0f)) != 0x7F800000 ||
      bits64(f64_mul(0x1.fffffffffffffp1023, 2)) != 0x7FF0000000000000ULL)
    return 0;
  if (bits32(f32_add(1.0f, 0x1p-24f)) != 0x3F800000 ||
      bits32(f32_add(0x1.000002p0f, 0x1p-24f)) != 0x3F800002 ||
      bits64(f64_add(1.0, 0x1p-53)) != 0x3FF0000000000000ULL ||
      bits64(f64_add(0x1.0000000000001p0, 0x1p-53)) !=
          0x3FF0000000000002ULL ||
      bits32(f32_div(0x1p-126f, 2)) != 0x00400000 ||
      bits64(f64_div(0x1p-1022, 2)) != 0x0008000000000000ULL)
    return 0;
  return 1;
}

static int convert(void) {
  if (bits32(f32_from_s32(-16777219)) != 0xCB800002 ||
      bits32(f32_from_u32(0xFFFFFFFFU)) != 0x4F800000 ||
      bits64(f64_from_s32(-2147483647)) != bits64(-2147483647.0) ||
      bits64(f64_from_u32(0xF0000001U)) != bits64(4026531841.0) ||
      bits32(f32_from_s64(-9007199254740993LL)) != 0xDA000000 ||
      bits32(f32_from_u64(0x8000000000000001ULL)) != 0x5F000000 ||
      bits64(f64_from_s64(-9007199254740993LL)) != 0xC340000000000000ULL ||
      bits64(f64_from_u64(0x8000000000000401ULL)) != 0x43E0000000000001ULL)
    return 0;
  if (f32_to_s32(-123.75f) != -123 ||
      f32_to_u32(2147483904.0f) != 0x80000100 ||
      f64_to_s32(-2147483647.875) != -2147483647 ||
      f64_to_u32(4294967295.75) != 0xFFFFFFFFU ||
      f32_to_s64(-0x1p40f) != -0x10000000000LL ||
      f32_to_u64(0x1p63f) != 0x8000000000000000ULL ||
      f64_to_s64(-0x1.0000000000001p52) != -4503599627370497LL ||
      f64_to_u64(0x1.0000000000001p63) != 0x8000000000000800ULL)
    return 0;
  return bits64(extend_float(-1.5f)) == 0xBFF8000000000000ULL &&
         bits32(round_double(0x1.000001p0)) == 0x3F800000;
}

int exercise(void) {
  discarded_float();
  float f = 1.5f;
  if (arithmetic() && ieee_edges() && convert() && discarded_calls == 2 &&
      bits64(asm_double(1.5f, 2.25)) == 0xC002000000000000ULL &&
      bits64(sum_variadic(3, (signed char)-2, f, 2.25, (unsigned short)7)) ==
          bits64(11.75))
    counter = 42;
  return counter;
}

// CHECK-LABEL: _f32_add:
// CHECK: CALLA ___addsf3
// CHECK: MOVE -*A14,
// CHECK: MOVE {{A[0-9]+}}, *A14(-32), 1
// CHECK-LABEL: _f64_add:
// CHECK: CALLA ___adddf3
// CHECK: MOVE -*A14,
// CHECK: MOVE -*A14,
// CHECK: MOVE {{A[0-9]+}}, *A14(-64), 1
// CHECK: MOVE {{A[0-9]+}}, *A14(-32), 1
