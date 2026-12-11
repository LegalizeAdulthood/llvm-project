// REQUIRES: tms340-registered-target
// RUN: %clang --target=tms340-unknown-none -ffreestanding -mllvm -verify-machineinstrs -O2 -S %S/Inputs/integer-callee.c -o - | FileCheck %s

#include "Inputs/integer-arith.h"
#include <tms340/builtins.h>

volatile int counter = 1;
U64 (*volatile multiply)(U64, U64) = product;

int exercise(void) {
  const U64 a = 0xFEDCBA9876543210ULL;
  const U64 b = 0x200000013ULL;
  const S64 negative = -0x123456789ABCDELL;
  const S64 signed_divisor = 0x100000003LL;
  const S64 min = -0x7FFFFFFFFFFFFFFFLL - 1;
  int s[2];
  unsigned n[2];
  narrow(-12345, 67, 0xF0000004, 19, s, n);
  if (s[0] != -827115 || s[1] != -184 || narrow_remainder(-12345, 67) != -17 ||
      n[0] != 0xD000004C || n[1] != 211922728 ||
      narrow_unsigned_remainder(0xF0000004, 19) != 12)
    return 0;

  if (multiply(a, b) != 0xD70A3D70C83FB730ULL ||
      quotient(a, b) != 0x7F6E5D47ULL ||
      remainder(a, b) != 0x1012345CBULL ||
      quotient(b, a) != 0 || remainder(b, a) != b)
    return 0;

  U64 rem;
  if (__udivmoddi4(a, b, &rem) != 0x7F6E5D47ULL || rem != 0x1012345CBULL)
    return 0;

  if (signed_quotient(negative, signed_divisor) != -0x123456LL ||
      signed_remainder(negative, signed_divisor) != -0x78641FDCLL ||
      signed_quotient(min, 3) != -0x2AAAAAAAAAAAAAAALL ||
      signed_remainder(min, 3) != -0x2LL)
    return 0;

  if (shift_left(a, 0) != a || shift_left(a, 31) != 0x3B2A190800000000ULL ||
      shift_left(a, 32) != 0x7654321000000000ULL ||
      shift_right(a, 31) != 0x1FDB97530ULL ||
      shift_right(a, 32) != 0xFEDCBA98ULL ||
      shift_right(a, 63) != 1 ||
      shift_signed(negative, 31) != -0x2468ADLL ||
      shift_signed(negative, 63) != -1)
    return 0;

  if (widen(-12345) != -12345LL || join(0xFEDCBA98, 0x76543210) != a)
    return 0;
  counter = 42;
  return counter;
}

// CHECK-LABEL: _product:
// CHECK: CALLA ___muldi3
// CHECK-LABEL: _quotient:
// CHECK: CALLA ___udivdi3
// CHECK-LABEL: _remainder:
// CHECK: CALLA ___umoddi3
// CHECK-LABEL: _signed_quotient:
// CHECK: CALLA ___divdi3
// CHECK-LABEL: _signed_remainder:
// CHECK: CALLA ___moddi3
// CHECK-LABEL: _shift_left:
// CHECK: CALLA ___ashldi3
// CHECK-LABEL: _shift_right:
// CHECK: CALLA ___lshrdi3
// CHECK-LABEL: _shift_signed:
// CHECK: CALLA ___ashrdi3
// CHECK-LABEL: _narrow:
// CHECK-DAG: DIVS {{A[0-9]+}}, {{A(1|3|5|7|9|11)$}}
// CHECK-DAG: DIVU {{A[0-9]+}}, {{A(1|3|5|7|9|11)$}}
// CHECK-LABEL: _narrow_remainder:
// CHECK: MODS
// CHECK-LABEL: _narrow_unsigned_remainder:
// CHECK: MODU
