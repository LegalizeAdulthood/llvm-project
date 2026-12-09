; RUN: split-file %s %t
; RUN: llc -mtriple=tms340 -mcpu=tms34010 -filetype=obj %t/answer.ll -o %t/10.obj
; RUN: llc -mtriple=tms340 -mcpu=tms34020 -filetype=obj %t/answer.ll -o %t/20.obj
; RUN: %python %S/../../MC/TMS340/Inputs/print-ti-coff.py %t/10.obj | FileCheck %s --check-prefix=COFF -DCPU=1
; RUN: %python %S/../../MC/TMS340/Inputs/print-ti-coff.py %t/20.obj | FileCheck %s --check-prefix=COFF -DCPU=2
; RUN: not llc -mtriple=tms340 -mcpu=tms34030 %t/answer.ll -o %t.s 2>&1 | FileCheck %s --check-prefix=CPU
; RUN: not llc -mtriple=tms340 -mcpu=tms34010 -mattr=+tms34020 %t/answer.ll -o %t.s 2>&1 | FileCheck %s --check-prefix=FEATURE -DCPU=10 -DFEATURE=+tms34020
; RUN: not llc -mtriple=tms340 -mcpu=tms34020 -mattr=-tms34020 %t/answer.ll -o %t.s 2>&1 | FileCheck %s --check-prefix=FEATURE -DCPU=20 -DFEATURE=-tms34020
; RUN: not llc -mtriple=tms340 -mcpu=tms34020 -mattr=-ti-coff %t/answer.ll -o %t.s 2>&1 | FileCheck %s --check-prefix=FEATURE -DCPU=20 -DFEATURE=-ti-coff
; RUN: not llc -mtriple=tms340 -mcpu=tms34010 %t/attribute.ll -o %t.s 2>&1 | FileCheck %s --check-prefix=ATTRIBUTE

; COFF: magic=0090 {{.*}} flags=01[[CPU]]0
; COFF: data c8092a006009
; COFF: _answer value=0 section=1

; CPU: unsupported TMS340 code generation CPU 'tms34030'
; FEATURE: unsupported TMS340 code generation feature '[[FEATURE]]' for CPU 'tms340[[CPU]]'
; ATTRIBUTE: TMS340 function 'answer' uses CPU 'tms34020' but the output uses CPU 'tms34010'

;--- answer.ll
define i32 @answer() {
  ret i32 42
}

;--- attribute.ll
define i32 @answer() "target-cpu"="tms34020" {
  ret i32 42
}
