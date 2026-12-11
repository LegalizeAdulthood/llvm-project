// REQUIRES: tms340-registered-target
// RUN: %clang --target=tms340-unknown-none -mcpu=tms34020 -mfpu=tms34082 -mllvm -tms34082-inline-add=false -O2 -S %s -o - | FileCheck %s --check-prefix=FPU
// RUN: %clang --target=tms340-unknown-none -mcpu=tms34020 -O2 -S %s -o - | FileCheck %s --check-prefix=SOFT
// RUN: %clang --target=tms340-unknown-none -mcpu=tms34020 -mfpu=tms34082 -mfpu=none -O2 -S %s -o - | FileCheck %s --check-prefix=SOFT
// RUN: not %clang --target=tms340-unknown-none -mcpu=tms34010 -mfpu=tms34082 -S %s -o - 2>&1 | FileCheck %s --check-prefix=CPU
// RUN: not %clang --target=tms340-unknown-none -mcpu=tms34020 -mfpu=bad -S %s -o - 2>&1 | FileCheck %s --check-prefix=BAD

// FPU-LABEL: _add_f32:
// FPU: CALLA ___tms34082_addsf3
// SOFT-LABEL: _add_f32:
// SOFT: CALLA ___addsf3
// CPU: error: unsupported option '-mfpu=tms34082' for target 'tms34010'
// BAD: error: invalid value 'bad' in '-mfpu='

float add_f32(float a, float b) { return a + b; }
