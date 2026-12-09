// REQUIRES: tms340-registered-target
// RUN: %clang --target=tms340-unknown-none -fsyntax-only -Xclang -verify -DBAD_CONSTRAINTS %s
// RUN: not %clang --target=tms340-unknown-none -S -DBAD_FIELD %s -o %t.s 2>&1 | FileCheck %s --check-prefix=FIELD
// RUN: not %clang --target=tms340-unknown-none -S -DBAD_STATUS %s -o %t.s 2>&1 | FileCheck %s --check-prefix=STATUS
// RUN: not %clang --target=tms340-unknown-none -Werror -S -DBAD_RESERVED %s -o %t.s 2>&1 | FileCheck %s --check-prefix=RESERVED
// RUN: not %clang --target=tms340-unknown-none -S -DBAD_NONCONSTANT %s -o %t.s 2>&1 | FileCheck %s --check-prefix=NONCONSTANT
// RUN: not %clang --target=tms340-unknown-none -mcpu=tms34010 -S %s -o %t.s 2>&1 | FileCheck %s --check-prefix=CPU
// RUN: %clang --target=tms340-unknown-none -mcpu=tms34020 -S %s -o %t.s
// RUN: FileCheck %s --check-prefix=IDLE < %t.s

#ifdef BAD_CONSTRAINTS
void bad_constraints(unsigned arg, unsigned long long wide) {
  __asm__("" : "=z"(arg)); // expected-error {{invalid output constraint '=z'}}
  __asm__("" : : "J"(-32769)); // expected-error {{value '-32769' out of range for constraint 'J'}}
  __asm__("" : : "I"(0)); // expected-error {{value '0' out of range for constraint 'I'}}
  __asm__("" : : "I"(33)); // expected-error {{value '33' out of range for constraint 'I'}}
  __asm__("" : "+r"(wide)); // expected-error {{invalid output size for constraint '+r'}}
  __asm__("" : : : "Q0"); // expected-error {{unknown register name 'Q0' in asm}}
  __asm__("" : : : "F1"); // expected-error {{unknown register name 'F1' in asm}}
}
#elif defined(BAD_FIELD)
void bad_field(void) {
  __asm__ volatile("SETF 9, 0, 1");
  // FIELD: inline assembly must keep field 1 unsigned and 32 bits
}
#elif defined(BAD_STATUS)
void bad_status(unsigned status) {
  __asm__ volatile("PUTST %0" : : "r"(status));
  // STATUS: instruction may replace field 1 in inline assembly
}
#elif defined(BAD_RESERVED)
void bad_reserved(void) {
  __asm__ volatile("NOP" ::: "B15");
  // RESERVED: inline asm clobber list contains reserved registers: {{[sS][pP]}}
}
#elif defined(BAD_NONCONSTANT)
void bad_nonconstant(unsigned value) {
  __asm__ volatile("MOVK %1, %0" : "+r"(value) : "I"(value));
  // NONCONSTANT: {{(invalid operand for inline asm constraint|constraint 'I' expects an integer constant expression)}}
}
#else
void idle(void) {
  // CPU: instruction requires: TMS34020
  // IDLE: IDLE
  __asm__ volatile("IDLE");
}
#endif
