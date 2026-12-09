#include "floating.h"
#include <stdarg.h>

#define DEFINE_FP(Prefix, Real)                                              \
  Real Prefix##_add(Real a, Real b) { return a + b; }                         \
  Real Prefix##_sub(Real a, Real b) { return a - b; }                         \
  Real Prefix##_mul(Real a, Real b) { return a * b; }                         \
  Real Prefix##_div(Real a, Real b) { return a / b; }                         \
  unsigned Prefix##_compare(Real a, Real b) {                               \
    return (a == b) | ((a != b) << 1) | ((a < b) << 2) |                      \
           ((a <= b) << 3) | ((a > b) << 4) | ((a >= b) << 5) |               \
           (__builtin_isunordered(a, b) << 6);                               \
  }                                                                          \
  Real Prefix##_from_s32(int a) { return (Real)a; }                          \
  Real Prefix##_from_u32(unsigned a) { return (Real)a; }                     \
  Real Prefix##_from_s64(long long a) { return (Real)a; }                    \
  Real Prefix##_from_u64(unsigned long long a) { return (Real)a; }           \
  int Prefix##_to_s32(Real a) { return (int)a; }                             \
  unsigned Prefix##_to_u32(Real a) { return (unsigned)a; }                    \
  long long Prefix##_to_s64(Real a) { return (long long)a; }                  \
  unsigned long long Prefix##_to_u64(Real a) {                                \
    return (unsigned long long)a;                                             \
  }

DEFINE_FP(f32, float)
DEFINE_FP(f64, double)

float float_zero(void) { return -0.0f; }
double double_zero(void) { return -2.25; }
double extend_float(float f) { return f; }
float round_double(double d) { return (float)d; }

volatile unsigned discarded_calls = 1;

float discarded_float(void) {
  ++discarded_calls;
  return 1.25f;
}

double sum_variadic(unsigned seed, ...) {
  va_list args;
  va_start(args, seed);
  int n = va_arg(args, int);
  double a = va_arg(args, double);
  double b = va_arg(args, double);
  int m = va_arg(args, int);
  va_end(args);
  return a + b + seed + n + m;
}
