; RUN: llc -mtriple=tms340 -mcpu=tms34010 < %s | FileCheck %s
; RUN: llc -mtriple=tms340 -mcpu=tms34020 < %s | FileCheck %s

define i32 @choose(i32 %value) nounwind {
entry:
  %nonzero = icmp ne i32 %value, 0
  br i1 %nonzero, label %yes, label %no

yes:
  tail call void @action()
  ret i32 1

no:
  ret i32 2
}

declare void @action()

define i32 @answer() nounwind {
  ret i32 42
}
