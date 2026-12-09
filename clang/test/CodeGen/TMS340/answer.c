// REQUIRES: tms340-registered-target
// RUN: %clang --target=tms340-unknown-none -ffreestanding -S -emit-llvm %s -o - | FileCheck %s --check-prefix=IR -DCPU=10
// RUN: %clang --target=tms340-unknown-none -mcpu=tms34020 -ffreestanding -S -emit-llvm %s -o - | FileCheck %s --check-prefix=IR -DCPU=20
// RUN: %clang --target=tms340-unknown-none -mcpu=tms34010 -dM -E %s | FileCheck %s --check-prefix=MACROS -DCPU=10 --implicit-check-not=__TMS34020__
// RUN: %clang --target=tms340-unknown-none -mcpu=tms34020 -dM -E %s | FileCheck %s --check-prefix=MACROS -DCPU=20 --implicit-check-not=__TMS34010__
// RUN: %clang --target=tms340-unknown-none -ffreestanding -S %s -o - | FileCheck %s --check-prefix=ASM
// RUN: %clang --target=tms340-unknown-none -mcpu=tms34010 -ffreestanding -S -O2 %s -o - | FileCheck %s --check-prefix=ASM
// RUN: %clang --target=tms340-unknown-none -mcpu=tms34020 -ffreestanding -S -O2 %s -o - | FileCheck %s --check-prefix=ASM
// RUN: not %clang --target=tms340-unknown-none -mcpu=tms34030 -fsyntax-only %s 2>&1 | FileCheck %s --check-prefix=CPU
// RUN: not %clang_cc1 -triple tms340 -target-cpu tms34010 -target-feature +tms34020 -fsyntax-only %s 2>&1 | FileCheck %s --check-prefix=FEATURE -DFEATURE=+tms34020
// RUN: not %clang_cc1 -triple tms340 -target-cpu tms34020 -target-feature -tms34020 -fsyntax-only %s 2>&1 | FileCheck %s --check-prefix=FEATURE -DFEATURE=-tms34020
// RUN: not %clang_cc1 -triple tms340 -target-cpu tms34020 -target-feature -ti-coff -fsyntax-only %s 2>&1 | FileCheck %s --check-prefix=FEATURE -DFEATURE=-ti-coff

// IR: target datalayout = "e-m:t-p:32:8:32-i16:8:16-i32:8:32-i64:8:32-f32:8:32-f64:8:32-a:8:8-n32-S32"
// IR: define{{.*}} i32 @answer()
// IR: ret i32 42
// IR: "target-cpu"="tms340[[CPU]]"

// MACROS: #define __TMS340[[CPU]]__ 1
// MACROS: #define __TMS340__ 1

// ASM: .text
// ASM: .global _answer
// ASM-LABEL: _answer:
// ASM: MOVI 42, A8, W
// ASM-NEXT: RETS 0
// CPU: error: unknown target CPU 'tms34030'
// CPU: note: valid target CPU values are: tms34010, tms34020
// FEATURE: error: invalid feature combination: unsupported TMS340 code generation feature '[[FEATURE]]'

_Static_assert(sizeof(int) == 4, "32-bit int");
_Static_assert(sizeof(short) == 2, "16-bit short");
_Static_assert(sizeof(void *) == 4, "32-bit pointer representation");
_Static_assert((char)-1 < 0, "signed plain char");

int answer(void) { return 42; }
