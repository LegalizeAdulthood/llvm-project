// REQUIRES: tms340-registered-target, tms340-gspsim
// RUN: %clang --target=tms340-unknown-none -mcpu=tms34010 -ffreestanding -mllvm -verify-machineinstrs -O0 -S %s -o %t.s
// RUN: llvm-mc -triple=tms340 -mcpu=tms34010 -filetype=obj %t.s -o %t.obj
// RUN: %python %S/../../../../llvm/test/MC/TMS340/Inputs/print-ti-coff.py %t.obj | FileCheck %s
// RUN: %python %S/Inputs/run-answer.py tms34010 llvm-mc %t.s
//
// A 24-increment body takes 168 instruction words. The conditional jump
// skips it using the long relative encoding. The displacement also covers
// two NOPs emitted for jumps to the next instruction.
// CHECK: data {{[0-9a-f]*}}480bffff00caaa00

volatile int control;

#define REPEAT2(S) S S
#define REPEAT4(S) REPEAT2(REPEAT2(S))
#define REPEAT8(S) REPEAT2(REPEAT4(S))
#define REPEAT24(S) REPEAT8(S) REPEAT8(S) REPEAT8(S)

int answer(void) {
  control = 0;
  if (control)
    { REPEAT24(control += 1;) }
  return control + 42;
}
