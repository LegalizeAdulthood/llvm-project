; RUN: llvm-mc -triple=tms340 -mcpu=tms34010 -filetype=obj %s -o %t10
; RUN: llvm-mc -triple=tms340 -mcpu=tms34020 -filetype=obj %s -o %t20
; RUN: %python %S/Inputs/print-ti-coff.py %t10 | FileCheck %s
; RUN: %python %S/Inputs/print-ti-coff.py %t20 | FileCheck %s

; CHECK:      .data paddr=0 vaddr=0 bits=48
; CHECK-NEXT:   data 5a0000002d00
; CHECK-DAG:  first value=8 section=2
; CHECK-DAG:  mid value=11 section=2
; CHECK-DAG:  last value=29 section=2
; CHECK-DAG:  after value=29 section=2
; CHECK-DAG:  byteval value=32 section=2
; CHECK-DAG:  span value=21 section=-1

        .text
        NOP
        .data
        .global first, mid, last, after, byteval, span
        .byte 0x5a
first   .space 3
mid:
last:   .bes 18
after:
byteval .byte 0x2d
span    .set last-first
