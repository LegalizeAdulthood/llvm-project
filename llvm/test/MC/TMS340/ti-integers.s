; RUN: llvm-mc -triple=tms340 -mcpu=tms34010 -filetype=obj %s -o %t10
; RUN: llvm-mc -triple=tms340 -mcpu=tms34020 -filetype=obj %s -o %t20
; RUN: %python %S/Inputs/print-ti-coff.py %t10 | FileCheck %s
; RUN: %python %S/Inputs/print-ti-coff.py %t20 | FileCheck %s

; CHECK:      .data paddr=0 vaddr=0 bits=176
; CHECK-NEXT:   data 01003412020078563412030078563412010003000000
; CHECK-NEXT:   reloc address=128 {{.*}} type=0010
; CHECK-NEXT:   reloc address=144 {{.*}} type=0011
; CHECK-DAG:  wordval value=16 section=2
; CHECK-DAG:  intval value=48 section=2
; CHECK-DAG:  longval value=96 section=2
; CHECK-DAG:  ext value=0 section=0

        .ref ext
        .global wordval, intval, longval
        .text
        NOP
        .data
        .byte 1
wordval .word 0x1234
        .byte 2
intval: .int 0x12345678
        .byte 3
longval .long 0x12345678
        .word ext+1
        .long ext+3
