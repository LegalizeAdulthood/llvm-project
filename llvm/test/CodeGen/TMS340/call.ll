; RUN: llc -mtriple=tms340 -mcpu=tms34010 -O0 -verify-machineinstrs -stop-after=finalize-isel < %s | FileCheck %s
; RUN: llc -mtriple=tms340 -mcpu=tms34020 -O2 -verify-machineinstrs -stop-after=finalize-isel < %s | FileCheck %s

define i32 @caller() {
; CHECK-LABEL: name: caller
; CHECK: SaveProgramSP
; CHECK: PushArgument
; CHECK: PushArgument
; CHECK: CALLA @add, csr_tms340
; CHECK: COPY $a8
; CHECK: RETS 0
  %result = call i32 @add(i32 19, i32 23)
  ret i32 %result
}

define i32 @add(i32 %a, i32 %b) {
; CHECK-LABEL: name: add
; CHECK: offset: -8, size: 4
; CHECK: offset: -4, size: 4
; CHECK: MOVEmor %fixed-stack.
; CHECK: MOVEmor %fixed-stack.
; CHECK: ADDrr
; CHECK: RETS 2
  %result = add i32 %a, %b
  ret i32 %result
}
