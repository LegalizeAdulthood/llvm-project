; RUN: llvm-mc -triple=tms340 -filetype=obj %s -o %t
; RUN: %python %S/Inputs/print-ti-coff.py %t | FileCheck %s

; CHECK:      .text paddr=0 vaddr=0 bits=96
; CHECK-NEXT:   data 0003c0091400a00507000000
; CHECK:      .data paddr=0 vaddr=0 bits=32
; CHECK-NEXT:   data 14000100
; CHECK-DAG:  gap value=20 section=-1
; CHECK-DAG:  reverse value=1 section=-1
; CHECK-DAG:  remote value=0 section=0

K       .set 4
        .text
start:  NOP
finish:
gap     .set finish-start+K
reverse: .set start-finish+17
        .global gap, reverse
        MOVI gap,A0,W
        .ref remote
        MOVE @remote+7,A0
        .data
        .short gap, reverse
