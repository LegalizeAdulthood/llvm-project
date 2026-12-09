#include "integer-arith.h"

U64 product(U64 a, U64 b) { return a * b; }
U64 quotient(U64 a, U64 b) { return a / b; }
U64 remainder(U64 a, U64 b) { return a % b; }
S64 signed_quotient(S64 a, S64 b) { return a / b; }
S64 signed_remainder(S64 a, S64 b) { return a % b; }
U64 shift_left(U64 a, unsigned b) { return a << b; }
U64 shift_right(U64 a, unsigned b) { return a >> b; }
S64 shift_signed(S64 a, unsigned b) { return a >> b; }
S64 widen(int a) { return a; }
U64 join(unsigned hi, unsigned lo) { return ((U64)hi << 32) | lo; }

void narrow(int a, int b, unsigned ua, unsigned ub, int *s, unsigned *u) {
  s[0] = a * b;
  s[1] = a / b;
  u[0] = ua * ub;
  u[1] = ua / ub;
}

int narrow_remainder(int a, int b) { return a % b; }
unsigned narrow_unsigned_remainder(unsigned a, unsigned b) { return a % b; }
