// REQUIRES: tms340-registered-target
// RUN: %clang --target=tms340-unknown-none -ffreestanding -O2 -S -emit-llvm %s -o - | FileCheck %s

typedef __UINTPTR_TYPE__ uintptr_t;
typedef void (*entry_t)(void);

// PSIZE is a 16-bit I/O register on both TMS340 processors.
#define PSIZE 0xC0000150u

extern void marker(void);
extern int verify_addresses(entry_t code, volatile unsigned short *data);
volatile int counter = 1;

// CHECK-LABEL: define {{.*}} i32 @answer(
// CHECK: store volatile i16 2, ptr
// CHECK: load volatile i16, ptr
// CHECK: store volatile i16 8, ptr
// CHECK: load volatile i16, ptr
int answer(void) {
  volatile unsigned short *reg = (volatile unsigned short *)(uintptr_t)PSIZE;
  *reg = 2;
  unsigned first = *reg;
  *reg = 8;
  unsigned second = *reg;

  entry_t volatile entry = (entry_t)(uintptr_t)&marker;
  uintptr_t addr = (uintptr_t)reg;
  uintptr_t code = (uintptr_t)entry;
  int ok = first == 2 && second == 8 && addr == PSIZE && code != addr &&
           (code & 15) == 0 && (uintptr_t)(entry_t)0 == 0 &&
           verify_addresses(entry, reg);
  counter = ok ? 42 : 0;
  return counter;
}
