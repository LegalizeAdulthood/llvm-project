; RUN: not llc -mtriple=tms340 < %s 2>&1 | FileCheck %s

; CHECK: TMS340 code generation supports only C functions without arguments
define i32 @identity(i32 %x) {
  ret i32 %x
}
