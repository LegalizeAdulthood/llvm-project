// REQUIRES: tms340-registered-target
// RUN: %clang --target=tms340-unknown-none -ffreestanding -O2 -mllvm -verify-machineinstrs -S %S/Inputs/stack-callee.c -o - | FileCheck %s

#include "Inputs/stack-calls.h"

volatile int counter = 1;

int bounce(int depth, callback_t callback, volatile unsigned char *frame) {
  int child = recurse(depth - 1, callback);
  if (frame[0] != (unsigned char)(depth + 1) ||
      frame[4999] != (unsigned char)(depth + 2))
    return -1000;
  return child + depth;
}

int exercise(signed char s, unsigned short u) {
  int score = recurse(2, many_args);
  int zero = invoke_zero(no_args);
  counter = s == -3 && u == 65534 && score == 95 && zero == 7 ? 42 : 0;
  return counter;
}

// CHECK-LABEL: _recurse:
// CHECK: ADDI {{[0-9][0-9][0-9][0-9][0-9]+}}, A14{{$}}
// CHECK: CALLA _bounce
// CHECK: MOVE A13, [[SCRATCH:A[0-9]+]]
// CHECK-NEXT: ADDI {{[0-9][0-9][0-9][0-9][0-9]+}}, [[SCRATCH]]{{$}}
// CHECK-NEXT: MOVE *[[SCRATCH]](0), {{A[0-9]+}}, 1
// CHECK: CALL {{A[0-9]+}}
// CHECK: RETS 2
// CHECK-LABEL: _invoke_zero:
// CHECK: CALL {{A[0-9]+}}
// CHECK: RETS 2
