; RUN: llc -mtriple=tms340 -verify-machineinstrs < %s | FileCheck %s
; RUN: llc -mtriple=tms340 -mcpu=tms34020 -verify-machineinstrs < %s | FileCheck %s
; RUN: llc -mtriple=tms340 -verify-machineinstrs -stop-after=finalize-isel < %s | FileCheck %s --check-prefix=MIR

; CHECK:       .text
; CHECK:       .global _answer

define i32 @answer() {
; CHECK-LABEL: _answer:
; CHECK:       MOVI 42, A8, W
; CHECK-NEXT:  RETS 0
; MIR-LABEL: name: answer
; MIR:       [[VALUE:%[0-9]+]]:gr32 = MOVIW 42
; MIR-NEXT:  $a8 = COPY {{(killed )?}}[[VALUE]]
; MIR-NEXT:  RETS 0, implicit-def{{( dead)?}} $sp, implicit $sp, implicit $a8
  ret i32 42
}

define i32 @small() {
; CHECK-LABEL: _small:
; CHECK:       MOVK 32, A8
; CHECK-NEXT:  RETS 0
  ret i32 32
}

define i32 @wide() {
; CHECK-LABEL: _wide:
; CHECK:       MOVI 65536, A8
; CHECK-NEXT:  RETS 0
  ret i32 65536
}

define i32 @negative() {
; CHECK-LABEL: _negative:
; CHECK:       MOVI -32768, A8, W
; CHECK-NEXT:  RETS 0
  ret i32 -32768
}

define void @empty() {
; CHECK-LABEL: _empty:
; CHECK:       RETS 0
  ret void
}
