// REQUIRES: tms340-registered-target
// RUN: %clang --target=tms340-unknown-none -mcpu=tms34020 -mfpu=tms34082 -O2 -ffp-contract=off -fno-unroll-loops -S %s -o - | FileCheck %s --check-prefix=PAIRED
// RUN: %clang --target=tms340-unknown-none -mcpu=tms34020 -mfpu=tms34082 -x c++ -O2 -ffp-contract=off -fno-unroll-loops -S %s -o - | FileCheck %s --check-prefix=PAIRED
// RUN: %clang --target=tms340-unknown-none -mcpu=tms34020 -mfpu=tms34082 -mllvm -tms34082-inline-add=false -O2 -ffp-contract=off -fno-unroll-loops -S %s -o - | FileCheck %s --check-prefix=HELPERS
// RUN: %clang --target=tms340-unknown-none -mcpu=tms34020 -mfpu=tms34082 -DTEST_BOUNDARIES -O2 -ffp-contract=off -S %s -o - | FileCheck %s --check-prefix=BOUNDARY

// PAIRED-LABEL: _dot64:
// PAIRED: CMOVGC {{[AB][0-9]+}}, 77, 0
// PAIRED-NEXT: CMOVGC {{[AB][0-9]+}}, 4173, 0
// PAIRED-NEXT: CEXEC 0, 273, 0
// PAIRED-NEXT: CMOVGC {{[AB][0-9]+}}, 4173, 0
// PAIRED-NEXT: CEXEC 0, 131585, 0
// PAIRED-NEXT: CMOVCG {{[AB][0-9]+}}, 591, 0
// HELPERS-LABEL: _dot64:
// HELPERS: CALLA ___tms34082_mulsf3
// HELPERS: CALLA ___tms34082_addsf3

#ifndef DOT64
#define DOT64 dot64
#endif
#ifdef __cplusplus
extern "C"
#endif
float DOT64(const float *left, const float *right) {
  float acc = 0.0f;
  for (unsigned i = 0; i != 64; ++i)
    acc = acc + left[i] * right[i];
  return acc;
}

#ifdef TEST_BOUNDARIES
extern void consume_float(float);

// BOUNDARY-LABEL: _across_call:
// BOUNDARY: CALLA ___tms34082_mulsf3
// BOUNDARY: CALLA _consume_float
// BOUNDARY-NOT: CEXEC 0, 273, 0
float across_call(float a, float b, float acc) {
  float product = a * b;
  consume_float(product);
  return acc + product;
}

extern volatile float irq_a, irq_b, irq_acc;

// BOUNDARY-LABEL: _dot_interrupt:
// BOUNDARY-NOT: CMOVGC
// BOUNDARY: CALLA ___mulsf3
// BOUNDARY: CALLA ___addsf3
// BOUNDARY: RETI
__attribute__((interrupt)) void dot_interrupt(void) {
  irq_acc = irq_acc + irq_a * irq_b;
}
#endif
