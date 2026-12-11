extern float dot64(const float *, const float *);
extern float dot64_helpers(const float *, const float *);
extern float dot64_software(const float *, const float *);

static unsigned bits(float value) {
  return __builtin_bit_cast(unsigned, value);
}

#ifndef BENCHMARK
static int check(const float *left, const float *right, unsigned expected) {
  return bits(dot64(left, right)) == expected &&
         bits(dot64_helpers(left, right)) == expected &&
         bits(dot64_software(left, right)) == expected;
}
#endif

int answer(void) {
  float left[64], right[64];
#ifndef TEST_FALLBACK_ONLY
  __asm__ volatile("MOVF %0,CONFIG" : : "r"(0x24u) : "memory");
  for (unsigned i = 0; i != 64; ++i) {
    left[i] = (float)((i & 7) + 1);
    right[i] = (float)((i >> 3) + 1);
  }
#endif

#ifdef BENCHMARK
  __asm__ volatile(".global DOT_BEGIN\nDOT_BEGIN:" ::: "memory");
  unsigned result = bits(BENCHMARK(left, right));
  __asm__ volatile(".global DOT_END\nDOT_END:" : : "r"(result) : "memory");
  return result == 0x44a20000u ? 42 : 1;
#else
#ifndef TEST_FALLBACK_ONLY
  // Sum of (i * j) for i, j in [1, 8] is 1296.
  if (!check(left, right, 0x44a20000u))
    return 1;

  // Separately rounded: (1 + 2^-23)^2 rounds to 1 + 2^-22.
  // Adding 2^-24 is a tie, and the result keeps the even low bit.
  for (unsigned i = 0; i != 64; ++i) {
    left[i] = 0.0f;
    right[i] = 0.0f;
  }
  left[0] = 1.0f;
  right[0] = 0x1p-24f;
  left[1] = right[1] = 0x1.000002p0f;
  if (!check(left, right, 0x3f800002u))
    return 2;
#endif

  // Each multiply uses software. Each add cancels or starts from zero.
  for (unsigned i = 0; i != 64; ++i) {
    left[i] = 0x1p35f;
    right[i] = i & 1 ? -0x1p-35f : 0x1p-35f;
  }
  right[63] = -0x1p-34f;
  return check(left, right, 0xbf800000u) ? 42 : 3;
#endif
}
