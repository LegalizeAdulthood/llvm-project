int c_f_to_i(float);
int cpp_f_to_i(float);
int ref_f_to_i(float);
int c_d_to_i(double);
int cpp_d_to_i(double);
int ref_d_to_i(double);
float c_i_to_f(int);
float cpp_i_to_f(int);
float ref_i_to_f(int);
double c_i_to_d(int);
double cpp_i_to_d(int);
double ref_i_to_d(int);
float c_d_to_f(double);
float cpp_d_to_f(double);
float ref_d_to_f(double);
double c_f_to_d(float);
double cpp_f_to_d(float);
double ref_f_to_d(float);
unsigned c_f_to_u(float);
unsigned cpp_f_to_u(float);
unsigned ref_f_to_u(float);
unsigned c_d_to_u(double);
unsigned cpp_d_to_u(double);
unsigned ref_d_to_u(double);
float c_u_to_f(unsigned);
float cpp_u_to_f(unsigned);
float ref_u_to_f(unsigned);
double c_u_to_d(unsigned);
double cpp_u_to_d(unsigned);
double ref_u_to_d(unsigned);

#define SAME(Name, Value)                                                      \
  (c_##Name(Value) == ref_##Name(Value) && cpp_##Name(Value) == ref_##Name(Value))
#define F_BITS(X) __builtin_bit_cast(unsigned, (X))
#define D_BITS(X) __builtin_bit_cast(unsigned long long, (X))
#define SAME_BITS(Bits, Name, Value)                                            \
  (Bits(c_##Name(Value)) == Bits(ref_##Name(Value)) &&                           \
   Bits(cpp_##Name(Value)) == Bits(ref_##Name(Value)))
#define SAME_F(Name, Value) SAME_BITS(F_BITS, Name, Value)
#define SAME_D(Name, Value) SAME_BITS(D_BITS, Name, Value)

int answer(void) {
#ifndef TEST_FALLBACK_ONLY
  __asm__ volatile("MOVF %0,CONFIG" : : "r"(0x24u) : "memory");
  if (!SAME(f_to_i, 2147483520.0f) || !SAME(f_to_i, -16777218.0f) ||
      !SAME(d_to_i, 2147483647.0) || !SAME(d_to_i, -123456789.0))
    return 1;
  if (!SAME_F(i_to_f, 2147483647) || !SAME_F(i_to_f, 16777217) ||
      !SAME_D(i_to_d, -2147483647 - 1) || !SAME_D(i_to_d, 2147483647))
    return 2;
  if (!SAME_F(d_to_f, 0x1.000001p0) || !SAME_F(d_to_f, 0x1.000003p0) ||
      !SAME_D(f_to_d, 0x1.000002p0f) || !SAME_D(f_to_d, -0x1.fffffep0f))
    return 3;
#endif
  if (!SAME(f_to_i, -12.875f) || !SAME(f_to_i, -2147483648.0f) ||
      !SAME(d_to_i, 2147483647.75) || !SAME(d_to_i, -2147483648.0) ||
      !SAME(d_to_i, -12.875))
    return 4;
  if (!SAME_F(d_to_f, -0.0) || !SAME_F(d_to_f, 0x1p-149) ||
      !SAME_D(f_to_d, -0.0f) || !SAME_D(f_to_d, 0x1p-149f))
    return 5;
  if (!SAME(f_to_u, 2147483648.0f) || !SAME(d_to_u, 4294967295.75) ||
      !SAME_F(u_to_f, 0xffffffffu) || !SAME_D(u_to_d, 0xffffffffu))
    return 6;
  return 42;
}
