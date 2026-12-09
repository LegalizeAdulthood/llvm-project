; RUN: llvm-mc -triple=tms340 -mcpu=tms34010 -filetype=obj %s -o %t10
; RUN: llvm-mc -triple=tms340 -mcpu=tms34020 -filetype=obj %s -o %t20
; RUN: %python %S/Inputs/print-ti-coff.py %t10 | FileCheck %s
; RUN: %python %S/Inputs/print-ti-coff.py %t20 | FileCheck %s

; CHECK:      .text paddr=0 vaddr=0 bits=144
; CHECK-NEXT:   data 0003c0091400a00507000000a10503000000
; CHECK:      .data paddr=0 vaddr=0 bits=64
; CHECK-NEXT:   data 1400010003009000
; CHECK-DAG:  gap value=20 section=-1
; CHECK-DAG:  reverse value=1 section=-1
; CHECK-DAG:  remote value=0 section=0
; CHECK-DAG:  alias value=3 section=1

K       .set 4
        .text
start:  NOP
finish:
gap     .set finish-start+K
reverse: .set start-finish+17
alias   .set start+3
        .global gap, reverse, alias
        MOVI gap,A0,W
        .ref remote
        MOVE @remote+7,A0
        MOVE @alias,A1
pclen   .set $-start
        .data
delta   .set alias-start
        .short gap, reverse, delta, pclen
