; RUN: llc -mtriple=tms340 -mcpu=tms34010 -O0 -verify-machineinstrs -stop-after=finalize-isel < %s | FileCheck %s
; RUN: llc -mtriple=tms340 -mcpu=tms34020 -O2 -verify-machineinstrs -stop-after=finalize-isel < %s | FileCheck %s

@memory = global i32 0

define i32 @signed_boundary(i32 %value) {
; CHECK-LABEL: name: signed_boundary
; CHECK: CMPIL {{.*}}, -32769, implicit-def $st
; CHECK-NEXT: JRGT %bb.{{[0-9]+}}, implicit $st
  %cond = icmp slt i32 %value, -32768
  br i1 %cond, label %read, label %exit

read:
  %result = load volatile i32, ptr @memory
  ret i32 %result

exit:
  ret i32 42
}

define i32 @unsigned_boundary(i32 %value) {
; CHECK-LABEL: name: unsigned_boundary
; CHECK: CMPIW {{.*}}, 32767, implicit-def $st
; CHECK-NEXT: JRHI %bb.{{[0-9]+}}, implicit $st
  %cond = icmp ult i32 %value, 32768
  br i1 %cond, label %read, label %exit

read:
  %result = load volatile i32, ptr @memory
  ret i32 %result

exit:
  ret i32 42
}
