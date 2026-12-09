// REQUIRES: tms340-registered-target
// RUN: %clang --target=tms340-unknown-none -ffreestanding -O0 -S -emit-llvm %s -o - | FileCheck %s
// RUN: %clang --target=tms340-unknown-none -ffreestanding -O0 -S -emit-llvm %S/Inputs/record-callee.c -o - | FileCheck %s --check-prefix=CALLEE

#include "Inputs/record-calls.h"

extern volatile int pair_calls;
volatile int counter = 1;

int exercise(void) {
  struct One one = {3};
  struct Pair pair = {11, 22};
  struct Packed packed = {19, 30, 4};
  struct One result = update_one(7, one);
  struct Pair changed = apply_pair(update_pair, pair, 5);
  struct Pair from_asm = asm_pair(7, pair, one);
  packed = update_packed(packed);
  counter = one.value == 3 && pair.x == 11 && pair.y == 22 &&
                    result.value == 10 && changed.x == 16 && changed.y == 17 &&
                    from_asm.x == 21 && from_asm.y == 32 &&
                    packed.value == 20 && packed.count == 36 &&
                    packed.tag == 7 && pair_calls == 4
                ? 42
                : 0;
  return counter;
}

// CHECK: call void @update_one(ptr {{.*}}sret(%struct.One){{.*}}, i32 {{.*}}, ptr {{.*}}byval(%struct.One)
// CHECK: call void @apply_pair(ptr {{.*}}sret(%struct.Pair){{.*}}, ptr {{.*}}@update_pair, ptr {{.*}}byval(%struct.Pair)
// CHECK: call void @asm_pair(ptr {{.*}}sret(%struct.Pair){{.*}}, i32 {{.*}}, ptr {{.*}}byval(%struct.Pair){{.*}}, ptr {{.*}}byval(%struct.One)
// CHECK: call void @update_packed(ptr {{.*}}sret(%struct.Packed){{.*}}, ptr {{.*}}byval(%struct.Packed)
// CALLEE-LABEL: define {{.*}}void @update_pair(
// CALLEE-SAME: sret(%struct.Pair){{.*}}, ptr {{.*}}byval(%struct.Pair){{.*}}, i32
// CALLEE-LABEL: define {{.*}}void @apply_pair(
// CALLEE: call void %{{[^ (]+}}(ptr {{.*}}sret(%struct.Pair){{.*}}, ptr {{.*}}byval(%struct.Pair)
