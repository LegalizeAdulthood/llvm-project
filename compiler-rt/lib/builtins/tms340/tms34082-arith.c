// Part of the LLVM Project, under the Apache License v2.0 with LLVM Exceptions.
// SPDX-License-Identifier: Apache-2.0 WITH LLVM-exception

// Keep the range wide enough for ordinary inputs and exclude exceptional
// results even after multiplication, division or cancellation. With unbiased
// exponents in [-30, 30], every nonzero result is normal and finite.
static int safe_exponent(unsigned bits) {
  unsigned exponent = (bits >> 23) & 255;
  return exponent >= 97 && exponent <= 157;
}

#define DEFINE_BINARY(Name, Opcode, ExtraGuard)                                \
  extern float __##Name(float, float);                                         \
  float __tms34082_##Name(float lhs, float rhs) {                                \
    unsigned a = __builtin_bit_cast(unsigned, lhs);                            \
    unsigned b = __builtin_bit_cast(unsigned, rhs);                            \
    if (!safe_exponent(a) || !safe_exponent(b) || !(ExtraGuard))                 \
      return __##Name(lhs, rhs);                                               \
    unsigned out;                                                              \
    __asm__ volatile("MOVF %1,RA0\n\tMOVF %2,RB0\n\t" Opcode                  \
                     " RA0,RB0,RA1\n\tMOVF RA1,%0"                           \
                     : "=r"(out) : "r"(a), "r"(b) : "memory");                  \
    return __builtin_bit_cast(float, out);                                     \
  }

// Leave exact cancellation, including its zero sign, to the software helper.
DEFINE_BINARY(subsf3, "SUBF", a != b)
DEFINE_BINARY(mulsf3, "MPYF", 1)
DEFINE_BINARY(divsf3, "DIVF", 1)
