// Part of the LLVM Project, under the Apache License v2.0 with LLVM Exceptions.
// SPDX-License-Identifier: Apache-2.0 WITH LLVM-exception

enum { COMPARE_IN_SOFTWARE = 2 };

static int compare_status(unsigned status) {
  // TI TMS34082 Designer's Handbook, Table 4-9: Z means equal, N less.
  if (status & (1u << 29))
    return 0;
  return (status & (1u << 31)) ? -1 : 1;
}

static int compare_float(float lhs, float rhs) {
  unsigned a = __builtin_bit_cast(unsigned, lhs);
  unsigned b = __builtin_bit_cast(unsigned, rhs);
  unsigned ea = (a >> 23) & 255, eb = (b >> 23) & 255;
  if (ea < 97 || ea > 157 || eb < 97 || eb > 157)
    return COMPARE_IN_SOFTWARE;
  unsigned status;
  __asm__ volatile("MOVF %1,RA0\n\tMOVF %2,RB0\n\t"
                   "CMPF RA0,RB0\n\tMOVF STATUS,%0"
                   : "=r"(status) : "r"(a), "r"(b) : "memory");
  return compare_status(status);
}

static int compare_double(double lhs, double rhs) {
  unsigned long long a = __builtin_bit_cast(unsigned long long, lhs);
  unsigned long long b = __builtin_bit_cast(unsigned long long, rhs);
  unsigned ha = a >> 32, hb = b >> 32;
  unsigned ea = (ha >> 20) & 2047, eb = (hb >> 20) & 2047;
  if (ea < 773 || ea > 1273 || eb < 773 || eb > 1273)
    return COMPARE_IN_SOFTWARE;
  unsigned status;
  __asm__ volatile("MOVD %1,%2,RA0\n\tMOVD %3,%4,RB0\n\t"
                   "CMPD RA0,RB0\n\tMOVF STATUS,%0"
                   : "=r"(status)
                   : "r"((unsigned)a), "r"(ha), "r"((unsigned)b), "r"(hb)
                   : "memory");
  return compare_status(status);
}

#define DEFINE_COMPARE(Name, Type, Compare)                                   \
  extern int __##Name(Type, Type);                                              \
  int __tms34082_##Name(Type a, Type b) {                                        \
    int result = Compare(a, b);                                                \
    return result == COMPARE_IN_SOFTWARE ? __##Name(a, b) : result;             \
  }

// LE and GE differ in their unordered return value. Keep the matching
// compiler-rt helper on the fallback path for each group of predicates.
DEFINE_COMPARE(lesf2, float, compare_float)
DEFINE_COMPARE(gesf2, float, compare_float)
DEFINE_COMPARE(ledf2, double, compare_double)
DEFINE_COMPARE(gedf2, double, compare_double)
