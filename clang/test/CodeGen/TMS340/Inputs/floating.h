#ifndef TMS340_FLOATING_H
#define TMS340_FLOATING_H

#define DECLARE_FP(Prefix, Real)                                              \
  Real Prefix##_add(Real, Real);                                             \
  Real Prefix##_sub(Real, Real);                                             \
  Real Prefix##_mul(Real, Real);                                             \
  Real Prefix##_div(Real, Real);                                             \
  unsigned Prefix##_compare(Real, Real);                                     \
  Real Prefix##_from_s32(int);                                               \
  Real Prefix##_from_u32(unsigned);                                          \
  Real Prefix##_from_s64(long long);                                         \
  Real Prefix##_from_u64(unsigned long long);                                \
  int Prefix##_to_s32(Real);                                                 \
  unsigned Prefix##_to_u32(Real);                                            \
  long long Prefix##_to_s64(Real);                                           \
  unsigned long long Prefix##_to_u64(Real)

DECLARE_FP(f32, float);
DECLARE_FP(f64, double);
#undef DECLARE_FP

float float_zero(void);
double double_zero(void);
double extend_float(float);
float round_double(double);
double sum_variadic(unsigned, ...);
double asm_double(float, double);
float discarded_float(void);
extern volatile unsigned discarded_calls;

#endif
