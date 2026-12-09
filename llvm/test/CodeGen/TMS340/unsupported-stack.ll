; RUN: split-file %s %t
; RUN: not llc -mtriple=tms340 < %t/vla.ll 2>&1 | FileCheck %s --check-prefix=DYNAMIC
; RUN: not llc -mtriple=tms340 < %t/save.ll 2>&1 | FileCheck %s --check-prefix=DYNAMIC
; RUN: not llc -mtriple=tms340 < %t/restore.ll 2>&1 | FileCheck %s --check-prefix=DYNAMIC
; RUN: not llc -mtriple=tms340 < %t/musttail.ll 2>&1 | FileCheck %s --check-prefix=TAIL

; DYNAMIC: TMS340 does not support dynamic program-stack allocation
; TAIL: TMS340 code generation does not support musttail

;--- vla.ll
define void @vla(i32 %n) {
  %buf = alloca i8, i32 %n
  store volatile i8 42, ptr %buf
  ret void
}

;--- save.ll
declare ptr @llvm.stacksave()

define ptr @save() {
  %sp = call ptr @llvm.stacksave()
  ret ptr %sp
}

;--- restore.ll
declare void @llvm.stackrestore(ptr)

define void @restore(ptr %sp) {
  call void @llvm.stackrestore(ptr %sp)
  ret void
}

;--- musttail.ll
define i32 @indirect(ptr %fn) {
  %r = musttail call i32 %fn(ptr %fn)
  ret i32 %r
}
