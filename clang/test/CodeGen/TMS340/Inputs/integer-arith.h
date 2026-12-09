#ifndef TMS340_INTEGER_ARITH_H
#define TMS340_INTEGER_ARITH_H

typedef unsigned long long U64;
typedef long long S64;

U64 product(U64, U64);
U64 quotient(U64, U64);
U64 remainder(U64, U64);
S64 signed_quotient(S64, S64);
S64 signed_remainder(S64, S64);
U64 shift_left(U64, unsigned);
U64 shift_right(U64, unsigned);
S64 shift_signed(S64, unsigned);
S64 widen(int);
U64 join(unsigned, unsigned);
void narrow(int, int, unsigned, unsigned, int *, unsigned *);
int narrow_remainder(int, int);
unsigned narrow_unsigned_remainder(unsigned, unsigned);

#endif
