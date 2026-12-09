// REQUIRES: tms340-registered-target
// RUN: %clang --target=tms340-unknown-none -ffreestanding -O2 -S -emit-llvm %s -o %t.ll
// RUN: FileCheck %s --check-prefix=IR < %t.ll
// RUN: llc -verify-machineinstrs -filetype=obj %t.ll -o %t.obj
// RUN: llc -verify-machineinstrs -stop-after=virt-reg-rewriter %t.ll -o %t.mir
// RUN: FileCheck %s --check-prefix=MIR < %t.mir

volatile int counter = 1;
static unsigned buffer[2] = {5, 29};
static volatile unsigned input = 200;

// Keep old and extra live across the block. The clobber list leaves three
// allocatable registers for the two outputs and the address.
__attribute__((noinline)) unsigned firmware(unsigned *p, unsigned value,
                                            unsigned extra) {
  unsigned old = *p;
  unsigned result;
  __asm__ volatile("ADDK %[step], %[value]\n\t"
                   "MOVE %[value], *%[ptr], 1\n\t"
                   "SETF 8, 0, 0\n\t"
                   "MOVE *%[ptr], %[result], 0\n\t"
                   "MOVI 1, A0, W"
                   : [value] "+&r"(value), [result] "=&r"(result)
                   : [ptr] "r"(p), [step] "I"(32)
                   : "A0", "a1", "A2", "a3", "a4", "a5", "a6", "a7", "a8",
                     "a9", "memory");
  return old + extra + *p + result;
}

// IR-LABEL: define{{.*}} @firmware(
// IR: call i32 @llvm.fshl.i32
// IR: call { i32, i32 } asm sideeffect "ADDK
// IR-SAME: "=&r,=&r,r,I,0,~{a0},~{a1},~{a2},{{.*}}~{memory},~{st},~{f0}"
// MIR-LABEL: name: firmware
// MIR: type: spill-slot
// MIR: INLINEASM

int answer(void) {
  unsigned value = input;
  if (firmware(buffer, value, 7) != 476 || buffer[0] != 232)
    return 1;

  unsigned *next = buffer;
  __asm__("ADDK %1, %0" : "+r"(next) : "I"(32));
  if (next != buffer + 1 || *next != 29)
    return 2;

  unsigned *direct;
  __asm__("MOVI %1, %0, L" : "=r"(direct) : "i"(buffer + 1));
  if (direct != next)
    return 6;

  unsigned tied;
  __asm__("ADDI %[imm], %[sum], W"
          : [sum] "=r"(tied)
          : "[sum]"(value), [imm] "J"(-32768));
  if (tied != value - 32768u)
    return 3;

  register unsigned fixed __asm__("A3") = value;
  __asm__("ADDK %1, %0" : "+r"(fixed) : "I"(1) : "cc");
  if (fixed != 201)
    return 4;

  unsigned char small = value;
  __asm__("ADDK %1, %0" : "+r"(small) : "I"(1) : "F0");
  if (small != 201)
    return 5;

  __asm__ volatile("DINT" ::: "memory");
  counter = 42;
  return counter;
}

// IR-LABEL: define{{.*}} @answer(
// IR: call i32 asm "ADDK $1, $0", "=r,I,0,~{st},~{f0}"
// IR: call i32 @llvm.fshl.i32({{.*}}, i32 29)
// IR: call i32 asm "ADDI $2, $0, W", "=r,0,J,~{st},~{f0}"
