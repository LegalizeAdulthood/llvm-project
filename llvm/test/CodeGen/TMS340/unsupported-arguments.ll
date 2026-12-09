; RUN: not llc -mtriple=tms340 < %s 2>&1 | FileCheck %s

; CHECK: TMS340 code generation requires non-variadic C calls
define i32 @variadic(i32 %x, ...) {
  ret i32 %x
}
