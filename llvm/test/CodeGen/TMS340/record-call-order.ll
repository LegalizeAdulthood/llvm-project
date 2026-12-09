; RUN: llc -mtriple=tms340 -verify-machineinstrs < %s | FileCheck %s

%Pair = type { i32, i32 }
@result = global %Pair zeroinitializer, align 4

; The IR lists the hidden pointer second. The TI ABI still puts it in
; the last pushed slot, at FP minus 32 bits.
define void @write_pair(i32 %value, ptr sret(%Pair) align 4 %out) {
  store i32 %value, ptr %out, align 4
  %second = getelementptr inbounds %Pair, ptr %out, i32 0, i32 1
  store i32 2, ptr %second, align 4
  ret void
}

; CHECK-LABEL: _write_pair:
; CHECK: MOVE *A13(-32), [[DEST:A[0-9]+]], 1
; CHECK: CMPI 0, [[DEST]], W
; CHECK: MOVE *A13(-64), {{A[0-9]+}}, 1
; CHECK: RETS 2

define void @caller() {
  call void @write_pair(i32 23, ptr sret(%Pair) align 4 @result)
  ret void
}

; CHECK-LABEL: _caller:
; CHECK: MOVK 23, [[SCALAR:A[0-9]+]]
; CHECK: MOVE [[SCALAR]], *A14+, 1
; CHECK: MOVI _result, [[RESULT:A[0-9]+]]
; CHECK: MOVE [[RESULT]], *A14+, 1
; CHECK: CALLA _write_pair
