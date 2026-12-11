// REQUIRES: tms340-registered-target
// RUN: %clang --target=tms340-unknown-none -mcpu=tms34020 -mfpu=tms34082 -O2 -S %s -o - | FileCheck %s --check-prefix=FPU
// RUN: %clang --target=tms340-unknown-none -mcpu=tms34020 -O2 -S %s -o - | FileCheck %s --check-prefix=SOFT

// FPU-LABEL: _add_f64:
// FPU: CALLA ___tms34082_adddf3
// SOFT-LABEL: _add_f64:
// SOFT: CALLA ___adddf3

double add_f64(double a, double b) { return a + b; }
