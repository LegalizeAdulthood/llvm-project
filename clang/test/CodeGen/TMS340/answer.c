// REQUIRES: tms340-registered-target
// RUN: %clang --target=tms340-unknown-none -ffreestanding -S -emit-llvm %s -o - | FileCheck %s --check-prefix=IR
// RUN: %clang --target=tms340-unknown-none -ffreestanding -S %s -o - | FileCheck %s --check-prefix=ASM
// RUN: %clang --target=tms340-unknown-none -mcpu=tms34010 -ffreestanding -S -O2 %s -o - | FileCheck %s --check-prefix=ASM
// RUN: not %clang --target=tms340-unknown-none -mcpu=tms34020 -fsyntax-only %s 2>&1 | FileCheck %s --check-prefix=CPU

// IR: target datalayout = "e-m:t-p:32:32-i64:32-f64:32-n32-S32"
// IR: define{{.*}} i32 @answer()
// IR: ret i32 42
// IR: "target-cpu"="tms34010"

// ASM: .text
// ASM: .global _answer
// ASM-LABEL: _answer:
// ASM: MOVI 42, A8, W
// ASM-NEXT: RETS 0
// CPU: error: unknown target CPU 'tms34020'

_Static_assert(sizeof(int) == 4, "32-bit int");
_Static_assert(sizeof(short) == 2, "16-bit short");
_Static_assert(sizeof(void *) == 4, "32-bit pointer representation");
_Static_assert((char)-1 < 0, "signed plain char");

int answer(void) { return 42; }
