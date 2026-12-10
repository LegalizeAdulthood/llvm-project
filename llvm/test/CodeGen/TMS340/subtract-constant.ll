; RUN: llc -mtriple=tms340 -mcpu=tms34010 -verify-machineinstrs < %s | FileCheck %s
; RUN: llc -mtriple=tms340 -mcpu=tms34020 -verify-machineinstrs < %s | FileCheck %s

define i32 @subtract_one(i32 %value) {
; CHECK-LABEL: _subtract_one:
; CHECK: SUBK 1, A8
  %result = sub i32 %value, 1
  ret i32 %result
}

define i32 @add_minus_thirty_two(i32 %value) {
; CHECK-LABEL: _add_minus_thirty_two:
; CHECK: SUBK 32, A8
  %result = add i32 %value, -32
  ret i32 %result
}

define i32 @subtract_thirty_three(i32 %value) {
; CHECK-LABEL: _subtract_thirty_three:
; CHECK-NOT: SUBK
; CHECK: RETS
  %result = sub i32 %value, 33
  ret i32 %result
}

define i32 @add_positive(i32 %value) {
; CHECK-LABEL: _add_positive:
; CHECK: ADDK 32, A8
  %result = add i32 %value, 32
  ret i32 %result
}
