// REQUIRES: tms340-registered-target
// RUN: %clang --target=tms340-unknown-none -mcpu=tms34020 -mfpu=tms34082 -O0 -S %s -o - | FileCheck %s --check-prefix=INLINE --implicit-check-not=___tms34082_addsf3
// RUN: %clang --target=tms340-unknown-none -mcpu=tms34020 -mfpu=tms34082 -O2 -S %s -o - | FileCheck %s --check-prefix=INLINE --implicit-check-not=___tms34082_addsf3
// RUN: %clang --target=tms340-unknown-none -mcpu=tms34020 -mfpu=tms34082 -mllvm -tms34082-inline-add=false -O2 -S %s -o - | FileCheck %s --check-prefix=HELPER
// RUN: %clang --target=tms340-unknown-none -mcpu=tms34020 -mfpu=tms34082 -ffp-model=strict -O2 -S %s -o - | FileCheck %s --check-prefix=STRICT --implicit-check-not=CMOVGC --implicit-check-not=___tms34082_addsf3

// RUN: %clang --target=tms340-unknown-none -mcpu=tms34020 -mfpu=tms34082 -DTEST_COPROC_SCOPE -O2 -S %s -o - | FileCheck %s --check-prefix=SCOPE

// SCOPE: CEXEC 0, 1, 3
// SCOPE: CMOVGC {{[AB][0-9]+}}, {{[AB][0-9]+}}, 0, 321, 0
// SCOPE-NEXT: CMOVCG {{[AB][0-9]+}}, 335, 0
// INLINE-DAG: CMOVGC {{[AB][0-9]+}}, {{[AB][0-9]+}}, 0, 321, 0
// INLINE-DAG: CMOVCG {{[AB][0-9]+}}, 335, 0
// INLINE-DAG: CALLA ___addsf3
// HELPER: CALLA ___tms34082_addsf3
// STRICT: CALLA ___addsf3

#ifndef ADD_NAME
#define ADD_NAME f32_inline_add
#endif
float ADD_NAME(float a, float b) {
#ifdef TEST_COPROC_SCOPE
  __asm__ volatile(".coproc 3\n\tCEXEC 0,1" ::: "memory");
#endif
  return a + b;
}
