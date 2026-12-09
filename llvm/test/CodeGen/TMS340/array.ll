; RUN: opt -passes=sroa,instcombine,gvn -S < %s | FileCheck %s --check-prefix=OPT
; RUN: llc -mtriple=tms340 -mcpu=tms34010 -verify-machineinstrs < %s | FileCheck %s --check-prefix=ASM
; RUN: llc -mtriple=tms340 -mcpu=tms34020 -verify-machineinstrs -filetype=obj %s -o %t.obj
; RUN: %python %S/../../MC/TMS340/Inputs/print-ti-coff.py %t.obj | FileCheck %s --check-prefix=COFF

target datalayout = "e-m:t-p:32:8:32-i16:8:16-i32:8:32-i64:8:32-f32:8:32-f64:8:32-a:8:8-n32-S32"

@bytes = global [3 x i8] [i8 1, i8 2, i8 3], align 2
@words = global [2 x i32] [i32 11, i32 22], align 4
@bitaddr = global i32 ptrtoint (ptr addrspace(1) addrspacecast (ptr getelementptr inbounds ([3 x i8], ptr @bytes, i32 0, i32 2) to ptr addrspace(1)) to i32), align 4

; COFF: .bss paddr=0 vaddr=0 bits=128 raw=0
; COFF: .cinit paddr=0 vaddr=0 bits=272
; COFF-NEXT: data 020000000000010203000400200000000b0000001600000002006000000010000000

define ptr @last_byte() {
; ASM-LABEL: _last_byte:
; ASM: MOVI _bytes+16,
  ret ptr getelementptr inbounds ([3 x i8], ptr @bytes, i32 0, i32 2)
}

define i32 @second_word() {
; ASM-LABEL: _second_word:
; ASM: MOVE @_words+32, {{A[0-9]+}}, 1
  %word = load volatile i32, ptr getelementptr inbounds ([2 x i32], ptr @words, i32 0, i32 1), align 4
  ret i32 %word
}

define i32 @merge_loads(ptr %base) {
; OPT-LABEL: define i32 @merge_loads(
; OPT-NOT: alloca
; OPT: load i32, ptr
; OPT-NOT: load
; OPT: ret i32
  %slot = alloca ptr, align 4
  %word = getelementptr inbounds i32, ptr %base, i32 1
  store ptr %word, ptr %slot, align 4
  %p = load ptr, ptr %slot, align 4
  %a = load i32, ptr %p, align 4
  %byte = getelementptr inbounds i8, ptr %base, i32 4
  %b = load i32, ptr %byte, align 4
  %sum = add i32 %a, %b
  ret i32 %sum
}
