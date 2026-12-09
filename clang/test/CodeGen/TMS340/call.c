// REQUIRES: tms340-registered-target
// RUN: %clang --target=tms340-unknown-none -ffreestanding -mllvm -verify-machineinstrs -O0 -S %s -o - | FileCheck %s --check-prefix=CALL
// RUN: %clang --target=tms340-unknown-none -ffreestanding -mllvm -verify-machineinstrs -O2 -S %s -o - | FileCheck %s --check-prefix=CALL
// RUN: %clang --target=tms340-unknown-none -ffreestanding -mllvm -verify-machineinstrs -O0 -S %S/Inputs/add.c -o - | FileCheck %s --check-prefix=CALLEE

// CALL-DAG: .global _add
// CALL-DAG: .global _asm_check
// CALL-LABEL: _answer:
// CALL: MOVE A14, -*SP, 1
// CALL: MOVE {{A[0-9]+}}, *A14+, 1
// CALL: MOVE {{A[0-9]+}}, *A14+, 1
// CALL: CALLA _add
// CALL: RETS 0
// CALL-LABEL: _call_asm:
// CALL: CALLA _asm_check
// CALL: RETS 0

// CALLEE-LABEL: _add:
// CALLEE: MOVE A13, -*SP, 1
// CALLEE: MOVE A14, A13
// CALLEE: MOVE *A13(-32), {{A[0-9]+}}, 1
// CALLEE: MOVE *A13(-64), {{A[0-9]+}}, 1
// CALLEE: ADD {{A[0-9]+}}, {{A[0-9]+}}
// CALLEE: MOVE *SP({{[0-9]+}}), A14, 1
// CALLEE: MOVE *SP+, A13, 1
// CALLEE: RETS 2

extern int add(int, int);
extern int asm_check(signed char, unsigned short);

int answer(void) { return add(19, 23); }

int call_asm(void) { return asm_check(-2, 65520); }

int call_twice(void) {
  int first = add(12, 13);
  return first + add(8, 9);
}
