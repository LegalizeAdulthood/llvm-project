// REQUIRES: tms340-registered-target
// RUN: %clang --target=tms340-unknown-none -ffreestanding -S -emit-llvm %s -o - | FileCheck %s --check-prefix=USE
// RUN: %clang --target=tms340-unknown-none -ffreestanding -S -emit-llvm %S/Inputs/records-data.c -o %t.ll
// RUN: FileCheck %s --check-prefix=DEF < %t.ll
// RUN: llc -filetype=obj %t.ll -o %t.direct.obj
// RUN: %python %S/../../../../llvm/test/MC/TMS340/Inputs/print-ti-coff.py %t.direct.obj | FileCheck %s --check-prefix=COFF
// RUN: llc %t.ll -o %t.s
// RUN: llvm-mc -triple=tms340 -filetype=obj %t.s -o %t.asm.obj
// RUN: %python %S/../../../../llvm/test/MC/TMS340/Inputs/print-ti-coff.py %t.asm.obj | FileCheck %s --check-prefix=COFF
// RUN: %clang --target=tms340-unknown-none -mcpu=tms34020 -ffreestanding -O2 -c %S/Inputs/records-data.c -o %t.clang.obj
// RUN: %python %S/../../../../llvm/test/MC/TMS340/Inputs/print-ti-coff.py %t.clang.obj | FileCheck %s --check-prefix=COFF

#include "Inputs/records.h"

_Static_assert(sizeof(struct Item) == 11, "packed item stride");
_Static_assert(sizeof(struct Board) == 33, "packed board size");
_Static_assert(__builtin_offsetof(struct Board, items[1].value) == 15,
               "nested unaligned integer");
_Static_assert(__builtin_offsetof(struct Board, items[1].data) == 19,
               "nested unaligned pointer");

// USE: %struct.Board = type { i8, [2 x i8], [2 x %struct.Item], i32, i32 }
// USE: %struct.Item = type { i8, i32, i32, i16 }
// USE: @board = external dso_local global %struct.Board, align 4
// USE: %local = alloca %struct.Item, align 4
// USE: load i32, ptr {{.*}}, align 1
// USE: call i32 @llvm.fshr.i32
// USE: call i32 @update(ptr {{.*}}, ptr
// DEF: @payload = {{.*}}global [7 x i8] {{.*}}, align 4
// DEF: @board = {{.*}}global %struct.Board {{.*}}ptrtoint (ptr addrspace(1) addrspacecast
// DEF-SAME: i32 0 }, align 4

// COFF: .bss paddr=0 vaddr=0 bits=448 raw=0 reloc=0/0 line=0/0 flags=0580
// COFF: .cinit paddr=0 vaddr=0 bits=672 {{.*}}/9 line=
// COFF-NEXT: data 040000000000030407090d11130002004000000001000000110060000000020b0d046400000010000000110005c8000000280000001700380000000000000000020080010000000000000200a0010000050000f0
// COFF-NEXT: reloc address=16 symbol=[[PAYLOAD:[0-9]+]]
// COFF-NEXT: reloc address=128
// COFF-NEXT: reloc address=208
// COFF-NEXT: reloc address=304 symbol=[[PAYLOAD]]
// COFF-NEXT: reloc address=392 symbol=[[PAYLOAD]]
// COFF-NEXT: reloc address=440 symbol=[[PAYLOAD]]
// COFF-NEXT: reloc address=528 symbol=[[UPDATER:[0-9]+]] reserved=0 type=0011
// COFF-NEXT: reloc address=560 symbol=[[UPDATE:[0-9]+]] reserved=0 type=0011
// COFF-NEXT: reloc address=608 symbol=[[HIGHPTR:[0-9]+]] reserved=0 type=0011
// COFF-DAG: symbol [[PAYLOAD]] _payload value=0 section=2 type=0 storage=2 aux=0
// COFF-DAG: symbol [[UPDATER]] _updater value=384 section=2 type=0 storage=2 aux=0
// COFF-DAG: symbol [[UPDATE]] _update value=0 section=1 type=0 storage=2 aux=0
// COFF-DAG: symbol [[HIGHPTR]] _highptr value=416 section=2 type=0 storage=2 aux=0

int answer(void) {
  if (!probe_record())
    return 0;

  struct Item *item = &board.items[counter];
  struct Item local;
  local.tag = item->tag;
  local.value = 100;
  local.data = item->data;
  local.timer = item->timer;

  int delta = updater(&local.value, &local);
  delta += update(&item->value, item);

  int ok = local.data > payload && local.data < board.end &&
           board.end - local.data == 2 && local.data[-1] == 13 &&
           board.nil == 0 && local.tag == 5 && local.timer == 23 &&
           delta == 6 && local.value == 103 && item->value == 203 &&
           highptr == (volatile unsigned char *)0xf0000005u;
  counter = ok ? 42 : 0;
  return counter;
}
