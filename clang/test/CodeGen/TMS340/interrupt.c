// REQUIRES: tms340-registered-target
// RUN: %clang --target=tms340-unknown-none -ffreestanding -O2 -S -emit-llvm %s -o %t.ll
// RUN: FileCheck %s --check-prefix=IR < %t.ll
// RUN: llc -mcpu=tms34010 -verify-machineinstrs %t.ll -o - | FileCheck %s --check-prefix=ASM
// RUN: %clang --target=tms340-unknown-none -ffreestanding -fsyntax-only -DTEST_BAD -Xclang -verify %s
// RUN: %clang --target=tms340-unknown-none -x c++ -ffreestanding -fsyntax-only -DTEST_BAD -Xclang -verify %s

#ifdef TEST_BAD
__attribute__((interrupt)) int bad_object; // expected-error {{'interrupt' attribute only applies to functions}}
__attribute__((interrupt)) int bad_result(void); // expected-error {{TMS340 interrupt handler must have type 'void (void)'}}
__attribute__((interrupt)) void bad_arg(int x); // expected-error {{TMS340 interrupt handler must have type 'void (void)'}}
__attribute__((interrupt(1))) void bad_vector(void); // expected-error {{'interrupt' attribute takes no arguments}}
#ifdef __cplusplus
struct Invalid {
  __attribute__((interrupt)) void method(); // expected-error {{TMS340 interrupt handler must have type 'void (void)'}}
};
#endif
__attribute__((interrupt)) void handler(void);
void normal(void) {
  handler(); // expected-error {{interrupt service routine cannot be called directly}}
}
#else

volatile unsigned counter;

// Use both result registers in the handler via an ordinary helper call.
__attribute__((noinline)) static unsigned long long step(unsigned x) {
  volatile unsigned local = x + 40;
  unsigned value = local;
  return ((unsigned long long)value << 32) | (value + 1);
}

// IR-LABEL: define {{.*}} void @irq(
// IR-SAME: #[[IRQ:[0-9]+]]
// IR: call {{.*}}i64 @step
// IR: ret void
// IR: attributes #[[IRQ]] = { {{.*}}"tms340-interrupt"{{.*}} }
// ASM-LABEL: _irq:
// ASM: MMTM SP, A0
// ASM-NEXT: MMTM B15, B0
// ASM-NEXT: SETF 32, 0, 1
// ASM: CALLA _step
// ASM: MMFM B15, B0
// ASM-NEXT: MMFM SP, A0
// ASM-NEXT: RETI
__attribute__((interrupt)) void irq(void) {
  unsigned long long result = step(counter);
  // Exercise the interrupt saves for registers reserved from C allocation.
  __asm__ volatile("MOVI 0,B0,W\n\tMOVI 0,B14,W");
  counter = (unsigned)result + ((unsigned)(result >> 32) != 41);
}

int irqtest(void);

int answer(void) {
  counter = 1;
  unsigned field;
  __asm__ volatile("SETF 5, 0, 0\n\tTRAP 1\n\tMOVE *%1, %0, 0"
                   : "=r"(field)
                   : "r"(&counter)
                   : "memory");
  if (field != 10 || counter != 42)
    return 0;

  counter = 1;
  unsigned before = counter;
  int resumed = irqtest();
  unsigned after = counter;
  return resumed && before == 1 ? after : 0;
}

#endif
