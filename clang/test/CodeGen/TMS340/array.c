// REQUIRES: tms340-registered-target
// RUN: %clang --target=tms340-unknown-none -ffreestanding -S -emit-llvm %s -o - | FileCheck %s
// RUN: %clang --target=tms340-unknown-none -ffreestanding -O2 -mllvm -verify-machineinstrs -S %s -o %t.s
// RUN: llvm-mc -triple=tms340 -filetype=obj %t.s -o %t.asm.obj
// RUN: %clang --target=tms340-unknown-none -ffreestanding -O2 -mllvm -verify-machineinstrs -c %s -o %t.obj
// RUN: %python %S/../../../../llvm/test/MC/TMS340/Inputs/print-ti-coff.py %t.asm.obj | FileCheck %s --check-prefix=COFF
// RUN: %python %S/../../../../llvm/test/MC/TMS340/Inputs/print-ti-coff.py %t.obj | FileCheck %s --check-prefix=COFF

// COFF: .bss paddr=0 vaddr=0 bits=352 raw=0 reloc=0/0 line=0/0 flags=0580
// COFF: .cinit paddr=0 vaddr=0 bits=672 {{.*}}/10 line=0/0 flags=0040
// COFF-NEXT: data 0300000000000305070b0d0008004000000013000000170000001d0000001f0000000200c0000000010000000200e0000000200000000200000100000b000000020020010000080000000200400100000d0000f0
// COFF: reloc address=400 symbol=[[BYTES:[0-9]+]] reserved=0 type=0011
// COFF: reloc address=480 symbol=[[BYTES]] reserved=0 type=0011
// COFF: reloc address=560 symbol=[[BYTES]] reserved=0 type=0011
// COFF: symbol [[BYTES]] _bytes value=0 section=2 type=0 storage=2 aux=0

typedef __PTRDIFF_TYPE__ ptrdiff_t;
typedef __UINTPTR_TYPE__ uintptr_t;

volatile unsigned char bytes[5] = {3, 5, 7, 11, 13};
volatile int words[4] = {19, 23, 29, 31};
volatile int counter = 1;
volatile uintptr_t bitaddr = (uintptr_t)&bytes[4];
volatile uintptr_t bitplus = (uintptr_t)bytes + 11;
volatile unsigned char *volatile initial =
    (volatile unsigned char *)((uintptr_t)bytes + 8);
volatile unsigned char *volatile rawbase =
    (volatile unsigned char *)0xF0000005u + 1;

extern volatile unsigned char *advance(volatile unsigned char *);

// CHECK: @bitaddr = {{.*}}global i32 ptrtoint (ptr addrspace(1) addrspacecast
// CHECK: @rawbase = {{.*}}global i32 -268435443
__attribute__((noinline)) static int walk(volatile unsigned char *b,
                                          volatile int *w, int lo, int hi) {
  int sum = 0;
  for (int i = lo; i < hi; ++i)
    sum += b[i] + w[i];
  return sum;
}

// CHECK-LABEL: define{{.*}} @answer(
// CHECK: call ptr @advance(ptr
// CHECK: call i32 @llvm.fshl.i32
// CHECK: store volatile i32
// CHECK: call i32 @llvm.fshr.i32
int answer(void) {
  _Static_assert(sizeof(bytes) == 5 && sizeof(words) == 16, "C byte sizes");
  int i = counter;
  volatile unsigned char *volatile saved = advance(bytes);
  saved[-i] = 9;
  words[i + 1] += bytes[1];

  volatile int scratch[3];
  scratch[0] = 2;
  scratch[1] = 4;
  scratch[2] = 8;

  // This local array can be promoted and folded by the IR optimizer.
  unsigned char promoted[2];
  promoted[0] = 4;
  promoted[1] = 5;

  ptrdiff_t bdiff = saved - bytes;
  ptrdiff_t wdiff = words - (words + i + 1);
  uintptr_t bstep = (uintptr_t)(bytes + i) - (uintptr_t)bytes;
  uintptr_t wstep = (uintptr_t)(words + i) - (uintptr_t)words;
  // Exercise the full native pointer representation without dereferencing it.
  uintptr_t raw = (uintptr_t)advance(rawbase);
  volatile unsigned char *from_bits = (volatile unsigned char *)bitaddr;

  int ok = walk(bytes + 2, words + 2, -i - 1, i + 1) == 139 &&
           scratch[i] == 4 && promoted[0] + promoted[1] == 9 &&
           bdiff == 1 && wdiff == -2 && bytes + 4 - (bytes + 1) == 3 &&
           bstep == 8 && wstep == 32 && raw == 0xF0000015u &&
           bitaddr == (uintptr_t)&bytes[4] &&
           bitplus == (uintptr_t)bytes + 11 && initial == bytes + 1 &&
           from_bits == bytes + 4 && *from_bits == 13;
  counter = ok ? 42 : 0;
  return counter;
}

// CHECK-LABEL: define internal i32 @walk(
// CHECK: getelementptr inbounds i8, ptr
// CHECK: getelementptr inbounds i32, ptr
