// REQUIRES: tms340-registered-target
// RUN: %clang --target=tms340-unknown-none -mcpu=tms34010 -ffreestanding -O2 -S %s -o - | FileCheck %s --check-prefix=PORTABLE --implicit-check-not=RMO
// RUN: %clang --target=tms340-unknown-none -mcpu=tms34020 -ffreestanding -O2 -S %s -o - | FileCheck %s --check-prefix=NATIVE
// RUN: %clang --target=tms340-unknown-none -mcpu=tms34020 -ffreestanding -O2 -S -emit-llvm %s -o %t.ll
// RUN: FileCheck %s --check-prefix=IR < %t.ll
// RUN: llc -mcpu=tms34020 -verify-machineinstrs -stop-after=finalize-isel %t.ll -o - | FileCheck %s --check-prefix=MIR
// RUN: %clang --target=tms340-unknown-none -mcpu=tms34010 -ffreestanding -fsyntax-only -DTEST_BAD_CPU -Xclang -verify %s

volatile int counter = 1;
static volatile unsigned seed = 1;

// PORTABLE-LABEL: _scan_nonzero:
// PORTABLE: NEG
// PORTABLE: AND
// PORTABLE: LMO
// PORTABLE: MOVK 31,
// PORTABLE: XOR
// NATIVE-LABEL: _scan_nonzero:
// NATIVE: RMO
// IR-LABEL: define {{.*}} @scan_nonzero(
// IR: call {{.*}}i32 @llvm.cttz.i32(i32 {{[^,]+}}, i1 true)
// MIR-LABEL: name: scan_nonzero
// MIR: RMOrr {{.*}}implicit-def {{(dead )?}}$st
__attribute__((noinline)) unsigned scan_nonzero(unsigned x) {
#if defined(__TMS34020__) || defined(TEST_BAD_CPU)
  return __builtin_tms340_rmo(x);
#ifdef TEST_BAD_CPU
  // expected-error@-2 {{__builtin_tms340_rmo needs target feature tms34020}}
#endif
#else
  return __builtin_ctz(x);
#endif
}

// PORTABLE-LABEL: _scan_or_width:
// PORTABLE: LMO
// NATIVE-LABEL: _scan_or_width:
// NATIVE: RMO
__attribute__((noinline)) unsigned scan_or_width(unsigned x) {
  return x ? __builtin_ctz(x) : 32;
}

int answer(void) {
  unsigned bit = seed;
  for (unsigned i = 0; i < 32; ++i, bit <<= 1) {
    if (scan_nonzero(bit) != i || scan_or_width(bit) != i)
      return 0;
    if (i < 31 && scan_nonzero(bit | (bit << 1)) != i)
      return 0;
  }
  if (scan_or_width(0) != 32 || scan_nonzero(0xa5000100u) != 8)
    return 0;
  counter = 42;
  return counter;
}
