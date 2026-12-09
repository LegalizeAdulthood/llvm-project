// REQUIRES: tms340-registered-target
// RUN: %clang --target=tms340-unknown-none -mcpu=tms34010 -ffreestanding -O0 -S %s -o - | FileCheck %s --check-prefixes=CODE,INIT
// RUN: %clang --target=tms340-unknown-none -mcpu=tms34020 -ffreestanding -O2 -S %s -o - | FileCheck %s --check-prefixes=CODE,INIT
// RUN: %clang --target=tms340-unknown-none -mcpu=tms34020 -ffreestanding -O2 -DZERO_INITIALIZED -S %s -o - | FileCheck %s --check-prefix=CODE --implicit-check-not=.cinit

// CODE-LABEL: _answer:
// CODE:       MOVE @_counter, A8, 1
// CODE-NEXT:  ADDK 1, A8
// CODE-NEXT:  MOVE A8, @_counter, 1
// CODE-NEXT:  RETS 0
// CODE:       .global _counter
// CODE-NEXT:  .bss _counter, 32, 32
// INIT:       .sect ".cinit"
// INIT-NEXT:  .word 2
// INIT-NEXT:  .long _counter
// INIT-NEXT:  .long 41

#ifdef ZERO_INITIALIZED
volatile int counter;
#else
volatile int counter = 41;
#endif

int answer(void) { return ++counter; }
