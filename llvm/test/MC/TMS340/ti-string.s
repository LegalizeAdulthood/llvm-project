; RUN: llvm-mc -triple=tms340 -mcpu=tms34010 -filetype=obj %s -o %t10 2> %t10.log
; RUN: llvm-mc -triple=tms340 -mcpu=tms34020 -filetype=obj %s -o %t20 2> %t20.log
; RUN: %python %S/Inputs/print-ti-coff.py %t10 | FileCheck %s
; RUN: %python %S/Inputs/print-ti-coff.py %t20 | FileCheck %s
; RUN: FileCheck %s --check-prefix=WARN < %t10.log
; RUN: FileCheck %s --check-prefix=WARN < %t20.log

; CHECK:      .data paddr=0 vaddr=0 bits=112
; CHECK-NEXT:   data 41424334ff00442245465c6e4142
; CHECK-DAG:  letters value=0 section=2
; CHECK-DAG:  nul value=40 section=2
; CHECK-DAG:  tail value=48 section=2
; WARN: warning: TI string byte value truncated

        .text
        NOP
        .data
        .global letters, nul, tail
letters .string "AB", "C", 0x1234, -1
nul:    .byte 0
tail:   .string "D""E", "F\n"
        .byte "AB"
