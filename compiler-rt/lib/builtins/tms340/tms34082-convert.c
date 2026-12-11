// Part of the LLVM Project, under the Apache License v2.0 with LLVM Exceptions.
// SPDX-License-Identifier: Apache-2.0 WITH LLVM-exception

extern int __fixsfsi(float);
extern int __fixdfsi(double);
extern float __truncdfsf2(double);
extern double __extendsfdf2(float);

static double as_double(unsigned low, unsigned high) {
  return __builtin_bit_cast(double, ((unsigned long long)high << 32) | low);
}

float __tms34082_floatsisf(int value) {
  unsigned result;
  __asm__ volatile("MOVF %1,RA0\n\tCVIF RA0,RA1\n\tMOVF RA1,%0"
                   : "=r"(result) : "r"(value) : "memory");
  return __builtin_bit_cast(float, result);
}

double __tms34082_floatsidf(int value) {
  unsigned low, high;
  __asm__ volatile("MOVF %2,RA0\n\tCVID RA0,RA1\n\tMOVD RA1,%0,%1"
                   : "=r"(low), "=r"(high) : "r"(value) : "memory");
  return as_double(low, high);
}

int __tms34082_fixsfsi(float value) {
  unsigned bits = __builtin_bit_cast(unsigned, value);
  unsigned exponent = (bits >> 23) & 255;
  // C requires truncation toward zero. In the configured nearest-even
  // mode only already-integral, in-range inputs can use this command.
  if (exponent < 127 || exponent >= 158 ||
      (exponent < 150 && (bits & ((1u << (150 - exponent)) - 1))))
    return __fixsfsi(value);
  unsigned result;
  __asm__ volatile("MOVF %1,RA0\n\tCVFI RA0,RA1\n\tMOVF RA1,%0"
                   : "=r"(result) : "r"(bits) : "memory");
  return __builtin_bit_cast(int, result);
}

int __tms34082_fixdfsi(double value) {
  unsigned long long bits = __builtin_bit_cast(unsigned long long, value);
  unsigned high = bits >> 32;
  unsigned exponent = (high >> 20) & 2047;
  if (exponent < 1023 || exponent >= 1054 ||
      (bits & ((1ULL << (1075 - exponent)) - 1)))
    return __fixdfsi(value);
  unsigned result;
  __asm__ volatile("MOVD %1,%2,RA0\n\tCVDI RA0,RA1\n\tMOVF RA1,%0"
                   : "=r"(result) : "r"((unsigned)bits), "r"(high) : "memory");
  return __builtin_bit_cast(int, result);
}

float __tms34082_truncdfsf2(double value) {
  unsigned long long bits = __builtin_bit_cast(unsigned long long, value);
  unsigned high = bits >> 32;
  unsigned exponent = (high >> 20) & 2047;
  if (exponent < 897 || exponent > 1149)
    return __truncdfsf2(value);
  unsigned result;
  __asm__ volatile("MOVD %1,%2,RA0\n\tCVDF RA0,RA1\n\tMOVF RA1,%0"
                   : "=r"(result) : "r"((unsigned)bits), "r"(high) : "memory");
  return __builtin_bit_cast(float, result);
}

double __tms34082_extendsfdf2(float value) {
  unsigned bits = __builtin_bit_cast(unsigned, value);
  unsigned exponent = (bits >> 23) & 255;
  if (exponent == 0 || exponent == 255)
    return __extendsfdf2(value);
  unsigned low, high;
  __asm__ volatile("MOVF %2,RA0\n\tCVFD RA0,RA1\n\tMOVD RA1,%0,%1"
                   : "=r"(low), "=r"(high) : "r"(bits) : "memory");
  return as_double(low, high);
}
