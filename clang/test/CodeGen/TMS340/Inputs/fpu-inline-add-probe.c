extern float f32_inline_o0(float, float);
extern float f32_inline_o2(float, float);
extern float f32_helper(float, float);
extern float __addsf3(float, float);

static int same(unsigned lhs, unsigned rhs) {
  float a = __builtin_bit_cast(float, lhs);
  float b = __builtin_bit_cast(float, rhs);
  unsigned expected = __builtin_bit_cast(unsigned, __addsf3(a, b));
  return __builtin_bit_cast(unsigned, f32_inline_o0(a, b)) == expected &&
         __builtin_bit_cast(unsigned, f32_inline_o2(a, b)) == expected &&
         __builtin_bit_cast(unsigned, f32_helper(a, b)) == expected;
}

int answer(void) {
#ifndef TEST_FALLBACK_ONLY
  __asm__ volatile("MOVF %0,CONFIG" : : "r"(0x24u) : "memory");
  if (!same(0x3f800001u, 0x40000002u) ||
      !same(0x3f800000u, 0x33800000u) ||
      !same(0xbf800000u, 0xc0000000u))
    return 1;
#endif
  if (!same(0x3f800000u, 0xbf800000u) ||
      !same(0x80000000u, 0x80000000u) ||
      !same(0x00000001u, 0x00000002u) ||
      !same(0x7f7fffffu, 0x7f7fffffu) ||
      !same(0x7f800000u, 0xff800000u) ||
      !same(0x7fc12345u, 0x3f800000u))
    return 2;
  return 42;
}
