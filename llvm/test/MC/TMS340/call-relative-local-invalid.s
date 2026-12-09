; RUN: not llvm-mc -triple=tms340 -mcpu=tms34010 -mattr=-ti-coff -filetype=obj %s -o %t 2>&1 | FileCheck %s
; RUN: not llvm-mc -triple=tms340 -mcpu=tms34020 -mattr=-ti-coff -filetype=obj %s -o %t 2>&1 | FileCheck %s

entry:
        CALLR external_callee
        CALLR other_callee
        CALLR entry+1
        CALLR 1048576
        .section .other,"ax"
other_callee:
        NOP

; CHECK: error: relative jump target must be defined in the same section
; CHECK: error: relative jump target must be defined in the same section
; CHECK: error: branch target must be aligned to 16 bits
; CHECK: error: relative jump displacement does not fit signed 16 bits
