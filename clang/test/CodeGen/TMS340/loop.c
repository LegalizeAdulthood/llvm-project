// REQUIRES: tms340-registered-target
// RUN: %clang --target=tms340-unknown-none -mcpu=tms34010 -ffreestanding -mllvm -verify-machineinstrs -O0 -S %s -o - | FileCheck %s
// RUN: %clang --target=tms340-unknown-none -mcpu=tms34020 -ffreestanding -mllvm -verify-machineinstrs -O2 -S %s -o - | FileCheck %s
// RUN: %clang --target=tms340-unknown-none -mcpu=tms34020 -ffreestanding -mllvm -verify-machineinstrs -O3 -S %s -o - | FileCheck %s

// CHECK-LABEL: _signed_sum:
// CHECK: CMP
// CHECK: JR
// CHECK: ADD
// CHECK: RETS 2
// CHECK-LABEL: _unsigned_sum:
// CHECK: CMP
// CHECK: JR
// CHECK: ADD
// CHECK: RETS 2

volatile int loop_step;

__attribute__((noinline)) int signed_sum(int limit) {
  int sum = 0;
  for (int i = 0; i < limit; ++i)
    sum += i + loop_step;
  return sum;
}

__attribute__((noinline)) int unsigned_sum(unsigned start, unsigned limit) {
  int sum = 0;
  for (unsigned i = start; i < limit; ++i)
    sum += loop_step;
  return sum;
}

__attribute__((noinline)) int signed_boundary(int value) {
  return value < -32768;
}

__attribute__((noinline)) int unsigned_boundary(unsigned value) {
  return value < 32768;
}

int answer(void) {
  loop_step = 1;
  return signed_sum(8) + signed_sum(-3) + unsigned_sum(65530, 65534) +
         unsigned_sum(0x80000000u, 0) + signed_boundary(-32769) +
         signed_boundary(0x7fffffff) + unsigned_boundary(32767) +
         unsigned_boundary(32768);
}
