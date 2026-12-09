// REQUIRES: tms340-registered-target
// RUN: %clang --target=tms340-unknown-none -ffreestanding -O2 -S -emit-llvm %s -o %t.ll
// RUN: FileCheck %s < %t.ll
// RUN: llc -verify-machineinstrs -filetype=obj %t.ll -o %t.obj
// RUN: %clang --target=tms340-unknown-none -ffreestanding -fsyntax-only -DTEST_BAD_WIDTH -Xclang -verify %s

typedef __UINTPTR_TYPE__ uintptr_t;

#ifdef TEST_BAD_WIDTH
void bad_width(uintptr_t p, unsigned width) {
  __builtin_tms340_read_bits(p, width); // expected-error {{must be a constant integer}}
  __builtin_tms340_write_bits(p, 0, 1); // expected-error {{range [1, 32]}}
  __builtin_tms340_read_bits(p, 33); // expected-error {{range [1, 32]}}
}
#else

volatile int counter = 1;
static unsigned words[2];
static volatile uintptr_t field_address = (uintptr_t)words + 13;
static volatile uintptr_t high = 0xfffffff8u;

__attribute__((noinline)) static int round_trip(uintptr_t raw) {
  void *volatile saved = (void *)raw;
  return (uintptr_t)saved == raw && (saved == 0) == (raw == 0);
}

// CHECK-COUNT-2: call i32 asm sideeffect "SETF 7, 0, 0{{.*}}~{memory}
// CHECK: call void asm sideeffect "SETF 7, 0, 0{{.*}}~{memory}
// CHECK: call i32 asm sideeffect "SETF 32, 0, 0{{.*}}~{memory}
// CHECK: call void asm sideeffect "SETF 1, 0, 0{{.*}}~{memory}
int answer(void) {
  int correct = round_trip(0) + round_trip(0x80000000u);
  uintptr_t start = high;
  for (unsigned i = 0; i < 8; ++i)
    correct += round_trip(start + i);

  words[0] = 0xa55aa55au;
  words[1] = 0x12345678u;
  uintptr_t base = (uintptr_t)words;
  void *volatile field_pointer = (void *)field_address;
  uintptr_t field = (uintptr_t)field_pointer;

  unsigned first = __builtin_tms340_read_bits(field, 7);
  (void)__builtin_tms340_read_bits(field, 7);
  __builtin_tms340_write_bits(field, 7, 0x1d7);
  unsigned wide = __builtin_tms340_read_bits(base + 5, 32);
  __builtin_tms340_write_bits(base + 31, 1, 0);
  int ok = correct == 10 && first == 85 && wide == 0xc52ad72au &&
           words[0] == 0x255ae55au && words[1] == 0x12345678u;
  counter = ok ? 42 : 0;
  return counter;
}

#endif
