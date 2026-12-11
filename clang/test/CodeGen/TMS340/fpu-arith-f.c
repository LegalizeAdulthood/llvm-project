// REQUIRES: tms340-registered-target
// RUN: %clang --target=tms340-unknown-none -mcpu=tms34020 -mfpu=tms34082 -O2 -S %s -o - | FileCheck %s --check-prefix=FPU
// RUN: %clang --target=tms340-unknown-none -mcpu=tms34020 -O2 -S %s -o - | FileCheck %s --check-prefix=SOFT
// FPU: CALLA ___tms34082_subsf3
// FPU: CALLA ___tms34082_mulsf3
// FPU: CALLA ___tms34082_divsf3
// SOFT: CALLA ___subsf3
// SOFT: CALLA ___mulsf3
// SOFT: CALLA ___divsf3

typedef union {
  unsigned bits;
  float value;
} Single;

#ifndef TEST_PROBE
float sub_f32(float a, float b) { return a - b; }
float mul_f32(float a, float b) { return a * b; }
float div_f32(float a, float b) { return a / b; }
#else
extern float sub_f32(float, float);
extern float mul_f32(float, float);
extern float div_f32(float, float);
extern float __subsf3(float, float);
extern float __mulsf3(float, float);
extern float __divsf3(float, float);

static int same(unsigned lhs, unsigned rhs) {
  Single a = {.bits = lhs}, b = {.bits = rhs};
  return __builtin_bit_cast(unsigned, sub_f32(a.value, b.value)) ==
             __builtin_bit_cast(unsigned, __subsf3(a.value, b.value)) &&
         __builtin_bit_cast(unsigned, mul_f32(a.value, b.value)) ==
             __builtin_bit_cast(unsigned, __mulsf3(a.value, b.value)) &&
         __builtin_bit_cast(unsigned, div_f32(a.value, b.value)) ==
             __builtin_bit_cast(unsigned, __divsf3(a.value, b.value));
}

int answer(void) {
#ifndef TEST_FALLBACK_ONLY
  __asm__ volatile("MOVF %0,CONFIG" : : "r"(0x24u) : "memory");
  if (!same(0x40e00000u, 0x40400000u) ||
      !same(0x40400000u, 0x40e00000u) ||
      !same(0x3f800001u, 0xbf800000u))
    return 1;
#endif
  if (!same(0x80000000u, 0x00000000u) ||
      !same(0x3f800000u, 0x00000000u) ||
      !same(0x00000001u, 0x40000000u) ||
      !same(0x7f7fffffu, 0x40000000u) ||
      !same(0x7f800000u, 0xff800000u) ||
      !same(0x7fc12345u, 0x3f800000u))
    return 2;
  return 42;
}
#endif
