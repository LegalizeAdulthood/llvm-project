; RUN: not llvm-mc -triple=tms340 -mcpu=tms34010 -mattr=-ti-coff -filetype=obj %s -o %t 2>&1 | FileCheck %s
; RUN: not llvm-mc -triple=tms340 -mcpu=tms34020 -mattr=-ti-coff -filetype=obj %s -o %t 2>&1 | FileCheck %s

        MOVB A1, @ext+2147483648
        MOVB @ext-2147483649, A2
        MOVB @left-right, A3
        MOVB @outside, A4
        .set outside, 4294967296

; CHECK: error: bit address addend does not fit in signed 32 bits
; CHECK: error: bit address addend does not fit in signed 32 bits
; CHECK: error: bit address relocation requires one symbol and a constant addend
; CHECK: error: bit address does not fit in unsigned 32 bits
