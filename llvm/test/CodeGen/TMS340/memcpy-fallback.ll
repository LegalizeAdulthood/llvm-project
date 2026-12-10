; RUN: llc -mtriple=tms340 -mcpu=tms34020 -verify-machineinstrs -o - %s | FileCheck %s

declare void @llvm.memcpy.p0.p0.i32(ptr, ptr, i32, i1 immarg)

define void @volatile_copy(ptr %dst, ptr %src) {
; CHECK-LABEL: _volatile_copy:
; CHECK-NOT: BLMOVE
; CHECK-NOT: MOVE *{{A[0-9]+.*}}, *{{A[0-9]+}}
; CHECK: RETS
  call void @llvm.memcpy.p0.p0.i32(ptr align 4 %dst, ptr align 4 %src,
                                  i32 32, i1 true)
  ret void
}

define void @unaligned_block(ptr %dst, ptr %src) {
; CHECK-LABEL: _unaligned_block:
; CHECK-NOT: BLMOVE
; CHECK: CALLA _memcpy
  call void @llvm.memcpy.p0.p0.i32(ptr %dst, ptr %src, i32 128, i1 false)
  ret void
}
