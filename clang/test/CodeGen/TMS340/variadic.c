// REQUIRES: tms340-registered-target
// RUN: %clang --target=tms340-unknown-none -std=c23 -ffreestanding -S -emit-llvm -O0 %s -o - | FileCheck %s --check-prefix=CALLER
// RUN: %clang --target=tms340-unknown-none -std=c23 -ffreestanding -S -emit-llvm -O0 %S/Inputs/variadic-callee.c -o - | FileCheck %s

#include "Inputs/variadic.h"

unsigned char bytes[] = {2, 13, 4};
volatile int counter = 1;

int exercise(void) {
  signed char narrow = -7;
  unsigned short wide = 65530;
  _Bool flag = 1;
  unsigned fixed = fixed_checksum(5, 9, narrow, wide, &bytes[1],
                                  0xABCD1234UL, flag);
  unsigned variadic = checksum(5, 9, narrow, wide, &bytes[1],
                                0xABCD1234UL, flag);
  if (fixed == 65603 && variadic == fixed && no_named(39) == 39 &&
      no_extras(13) == 13 && no_args() == 7)
    counter = 42;
  return counter;
}

// CALLER-LABEL: define {{.*}}i32 @exercise(
// CALLER: sext i8 {{.*}} to i32
// CALLER: zext i16 {{.*}} to i32
// CALLER: call i32 (i32, i32, ...) @checksum(i32 {{.*}}, i32 {{.*}}, i32 {{.*}}, i32 {{.*}}, ptr {{.*}}, i32 {{.*}}, i32 {{.*}})
// CALLER: call i32 (...) @no_args()

// CHECK-LABEL: define {{.*}}i32 @checksum(
// CHECK: call void @llvm.va_start
// CHECK: sub i32 {{.*}}, 32
// CHECK: call void @llvm.va_copy
// CHECK: call void @llvm.va_end
// CHECK: call void @llvm.va_start
