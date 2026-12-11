// REQUIRES: tms340-registered-target
// RUN: %clang --target=tms340-unknown-none -mcpu=tms34020 -mfpu=tms34082 -O2 -S %s -o - | FileCheck %s --check-prefix=FPU
// RUN: %clang --target=tms340-unknown-none -mcpu=tms34020 -O2 -S %s -o - | FileCheck %s --check-prefix=SOFT
// FPU: CALLA ___tms34082_subdf3
// FPU: CALLA ___tms34082_muldf3
// FPU: CALLA ___tms34082_divdf3
// SOFT: CALLA ___subdf3
// SOFT: CALLA ___muldf3
// SOFT: CALLA ___divdf3

typedef union {
  unsigned long long bits;
  double value;
} Double;

#ifndef TEST_PROBE
double sub_f64(double a, double b) { return a - b; }
double mul_f64(double a, double b) { return a * b; }
long double div_f64(long double a, long double b) { return a / b; }
#else
extern double sub_f64(double, double);
extern double mul_f64(double, double);
extern long double div_f64(long double, long double);
extern double __subdf3(double, double);
extern double __muldf3(double, double);
extern double __divdf3(double, double);

static int same(unsigned long long lhs, unsigned long long rhs) {
  typedef unsigned long long Bits;
  Double a = {.bits = lhs}, b = {.bits = rhs};
  return __builtin_bit_cast(Bits, sub_f64(a.value, b.value)) ==
             __builtin_bit_cast(Bits, __subdf3(a.value, b.value)) &&
         __builtin_bit_cast(Bits, mul_f64(a.value, b.value)) ==
             __builtin_bit_cast(Bits, __muldf3(a.value, b.value)) &&
         __builtin_bit_cast(Bits, (double)div_f64(a.value, b.value)) ==
             __builtin_bit_cast(Bits, __divdf3(a.value, b.value));
}

int answer(void) {
#ifndef TEST_FALLBACK_ONLY
  __asm__ volatile("MOVF %0,CONFIG" : : "r"(0x24u) : "memory");
  if (!same(0x401c000000000001ULL, 0x4008000000000002ULL) ||
      !same(0x4008000000000002ULL, 0x401c000000000001ULL) ||
      !same(0x3ff0000000000001ULL, 0xbff0000000000000ULL))
    return 1;
#endif
  if (!same(0x8000000000000000ULL, 0x0000000000000000ULL) ||
      !same(0x3ff0000000000000ULL, 0x0000000000000000ULL) ||
      !same(0x0000000000000001ULL, 0x4000000000000000ULL) ||
      !same(0x7fefffffffffffffULL, 0x4000000000000000ULL) ||
      !same(0x7ff0000000000000ULL, 0xfff0000000000000ULL) ||
      !same(0x7ff8123456789abcULL, 0x3ff0000000000000ULL))
    return 2;
  return 42;
}
#endif
