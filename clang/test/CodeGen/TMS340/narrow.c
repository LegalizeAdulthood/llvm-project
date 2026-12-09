// REQUIRES: tms340-registered-target
// RUN: %clang --target=tms340-unknown-none -ffreestanding -S -emit-llvm %s -o - | FileCheck %s --check-prefix=IR
// RUN: %clang --target=tms340-unknown-none -ffreestanding -mllvm -verify-machineinstrs -O2 -S %s -o - | FileCheck %s --check-prefix=ASM

// IR-DAG: @schar = {{.*}}global i8 -128, align 2
// IR-DAG: @uchar = {{.*}}global i8 -1, align 2
// IR-DAG: @sshort = {{.*}}global i16 -32768, align 2
// IR-DAG: @ushort = {{.*}}global i16 -1, align 2
// IR-DAG: @counter = {{.*}}global i32 10, align 4

// ASM-LABEL: _answer:
// ASM: CALLA _seed_narrow
// ASM: MOVB @_schar,
// ASM: SETF 8, 0, 0
// ASM-NEXT: MOVE @_uchar, {{A[0-9]+}}, 0
// ASM: SETF 16, 1, 0
// ASM-NEXT: MOVE @_sshort, {{A[0-9]+}}, 0
// ASM: SETF 16, 0, 0
// ASM-NEXT: MOVE @_ushort, {{A[0-9]+}}, 0
// ASM: CALLA _disturb_field
// ASM: SETF 16, 0, 0
// ASM-NEXT: MOVE @_ushort, {{A[0-9]+}}, 0
// ASM: SETF 16, 0, 0
// ASM-NEXT: MOVE {{A[0-9]+}}, @_ushort, 0
// ASM: MOVE @_counter, {{A[0-9]+}}, 1
// ASM: .bss _schar, 8, 16
// ASM: .bss _sshort, 16, 16
// ASM: .bss _counter, 32, 32

_Static_assert((char)-1 < 0, "TI plain char is signed");
_Static_assert(sizeof(char) == 1 && sizeof(short) == 2 && sizeof(int) == 4,
               "TI integer widths");

volatile char schar = -128;
volatile unsigned char uchar = 255;
volatile short sshort = -32768;
volatile unsigned short ushort = 65535;
volatile int counter = 10;

extern void seed_narrow(void);
extern void disturb_field(void);

__attribute__((noinline)) int narrow_params(signed char a, unsigned short b) {
  return a + b;
}

__attribute__((noinline)) int narrow_convert(int n) {
  return (signed char)n + (unsigned short)n;
}

int answer(void) {
  seed_narrow();
  int hits = schar < -100;
  hits += uchar == 255;
  hits += sshort < -30000;
  hits += ushort == 65535;

  ++schar;
  uchar += 2;
  counter += 7;
  disturb_field();
  ushort += 2;
  ++sshort;
  ++counter;

  hits += schar == -127;
  hits += uchar == 1;
  hits += sshort == -32767;
  hits += ushort == 1;
  hits += narrow_params(-3, 5);
  hits += narrow_convert(-128) == 65280;
  return hits + counter + 13;
}
