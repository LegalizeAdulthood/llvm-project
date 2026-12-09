; RUN: split-file %s %t
; RUN: not llc -mtriple=tms340 < %t/wide.ll 2>&1 | FileCheck %s --check-prefix=WIDE
; RUN: not llc -mtriple=tms340 < %t/raw.ll 2>&1 | FileCheck %s --check-prefix=RAW

; WIDE: TMS340 calls require supported scalar arguments
; RAW: TMS340 requires target-lowered va_arg accesses

;--- wide.ll
define void @wide_argument(i128 %value) {
  ret void
}

;--- raw.ll
define ptr @raw_va_arg(ptr %list) {
  %value = va_arg ptr %list, ptr
  ret ptr %value
}
