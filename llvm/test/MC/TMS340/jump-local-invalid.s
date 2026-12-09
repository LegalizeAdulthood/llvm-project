; RUN: not llvm-mc -triple=tms340 -mcpu=tms34010 -mattr=-ti-coff -filetype=obj %s -o %t 2>&1 | FileCheck %s
; RUN: not llvm-mc -triple=tms340 -mcpu=tms34020 -mattr=-ti-coff -filetype=obj %s -o %t 2>&1 | FileCheck %s

here:
        JRUC external
        JRUC elsewhere
        DSJ A1, here+1
        DSJS A2, 1024
        JRUC 1048576, L
        .section .other,"ax"
elsewhere:
        NOP

; CHECK: error: relative jump target must be defined in the same section
; CHECK: error: relative jump target must be defined in the same section
; CHECK: error: branch target must be aligned to 16 bits
; CHECK: error: DSJS displacement must be between -31 and 31 words
; CHECK: error: relative jump displacement does not fit signed 16 bits
