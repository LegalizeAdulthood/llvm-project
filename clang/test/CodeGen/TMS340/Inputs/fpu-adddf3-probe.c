typedef union {
  unsigned long long bits;
  double value;
} Double;

extern double add_f64(double, double);
extern double asm_add_f64(double, double);
extern double __adddf3(double, double);

static int same(unsigned long long lhs, unsigned long long rhs) {
  Double a = {.bits = lhs};
  Double b = {.bits = rhs};
  Double direct = {.value = add_f64(a.value, b.value)};
  Double through_asm = {.value = asm_add_f64(a.value, b.value)};
  Double software = {.value = __adddf3(a.value, b.value)};
  return direct.bits == software.bits && through_asm.bits == software.bits;
}

int answer(void) {
#ifndef TEST_FALLBACK_ONLY
  // Coprocessor 0, low word first, IEEE round-to-nearest, exceptions off.
  __asm__ volatile("MOVF %0,CONFIG" : : "r"(0x24u) : "memory");
  if (!same(0x3ff0000000000001ULL, 0x4000000000000002ULL) ||
      !same(0x3ff0000000000000ULL, 0x3ca0000000000000ULL) ||
      !same(0xbff0000000000001ULL, 0xc000000000000002ULL))
    return 1;
#endif

  if (!same(0x3ff0000000000001ULL, 0xbff0000000000000ULL) ||
      !same(0x8000000000000000ULL, 0x8000000000000000ULL) ||
      !same(0x0000000000000001ULL, 0x0000000000000002ULL) ||
      !same(0x7fefffffffffffffULL, 0x7fefffffffffffffULL) ||
      !same(0x7ff0000000000000ULL, 0xfff0000000000000ULL) ||
      !same(0x7ff8123456789abcULL, 0x3ff0000000000000ULL))
    return 2;
  return 42;
}
