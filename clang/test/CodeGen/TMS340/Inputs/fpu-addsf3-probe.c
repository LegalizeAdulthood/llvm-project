typedef union {
  unsigned bits;
  float value;
} Single;

extern float add_f32(float, float);
extern float __addsf3(float, float);

static int same(unsigned lhs, unsigned rhs) {
  Single a = {.bits = lhs};
  Single b = {.bits = rhs};
  Single hardware = {.value = add_f32(a.value, b.value)};
  Single software = {.value = __addsf3(a.value, b.value)};
  return hardware.bits == software.bits;
}

int answer(void) {
#ifndef TEST_FALLBACK_ONLY
  // Coprocessor 0, default pipeline, IEEE round-to-nearest, exceptions off.
  __asm__ volatile("MOVF %0,CONFIG" : : "r"(0x24u) : "memory");
  if (!same(0x3f800000u, 0x40000000u) ||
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
