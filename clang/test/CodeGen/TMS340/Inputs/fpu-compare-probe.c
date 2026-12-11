extern unsigned c_cmp_f(float, float);
extern unsigned cpp_cmp_f(float, float);
extern unsigned ref_cmp_f(float, float);
extern unsigned c_cmp_d(double, double);
extern unsigned cpp_cmp_d(double, double);
extern unsigned ref_cmp_d(double, double);

static int same_f(unsigned lhs, unsigned rhs) {
  float a = __builtin_bit_cast(float, lhs);
  float b = __builtin_bit_cast(float, rhs);
  unsigned expected = ref_cmp_f(a, b);
  return c_cmp_f(a, b) == expected && cpp_cmp_f(a, b) == expected;
}

static int same_d(unsigned long long lhs, unsigned long long rhs) {
  double a = __builtin_bit_cast(double, lhs);
  double b = __builtin_bit_cast(double, rhs);
  unsigned expected = ref_cmp_d(a, b);
  return c_cmp_d(a, b) == expected && cpp_cmp_d(a, b) == expected;
}

int answer(void) {
#ifndef TEST_FALLBACK_ONLY
  __asm__ volatile("MOVF %0,CONFIG" : : "r"(0x24u) : "memory");
  if (!same_f(0x3f800000u, 0x40400000u) ||
      !same_f(0xbf800000u, 0xbf800000u) ||
      !same_f(0x40400000u, 0x3f800000u) ||
      !same_d(0x3ff0000000000001ULL, 0x3ff0000000000002ULL) ||
      !same_d(0xbff0000000000000ULL, 0xbff0000000000000ULL) ||
      !same_d(0x3ff0000000000002ULL, 0x3ff0000000000001ULL))
    return 1;
#endif
  if (!same_f(0u, 0x80000000u) || !same_f(0x7fc12345u, 0x3f800000u) ||
      !same_f(0x3f800000u, 0x7f800001u) ||
      !same_f(0xff800000u, 0x7f800000u) ||
      !same_d(0ULL, 0x8000000000000000ULL) ||
      !same_d(0x7ff8123456789abcULL, 0x3ff0000000000000ULL) ||
      !same_d(0x3ff0000000000000ULL, 0x7ff0000000000001ULL) ||
      !same_d(0xfff0000000000000ULL, 0x7ff0000000000000ULL))
    return 2;
  return 42;
}
