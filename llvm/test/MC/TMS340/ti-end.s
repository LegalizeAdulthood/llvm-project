; RUN: split-file %s %t
; RUN: llvm-mc -triple=tms340 -mcpu=tms34010 -filetype=obj %t/end.s -o %t/end10
; RUN: llvm-mc -triple=tms340 -mcpu=tms34010 -filetype=obj %t/eof.s -o %t/eof10
; RUN: cmp %t/end10 %t/eof10
; RUN: llvm-mc -triple=tms340 -mcpu=tms34020 -filetype=obj %t/end.s -o %t/end20
; RUN: llvm-mc -triple=tms340 -mcpu=tms34020 -filetype=obj %t/eof.s -o %t/eof20
; RUN: cmp %t/end20 %t/eof20
; RUN: %python %S/Inputs/print-ti-coff.py %t/end10 | FileCheck %s

; CHECK:      .text paddr=0 vaddr=0 bits=48
; CHECK-NEXT:   data a00505000000
; CHECK-NEXT:   reloc address=16 {{.*}} type=0011
; CHECK-DAG:  entry value=0 section=1 type=0 storage=2 aux=0
; CHECK-DAG:  remote value=0 section=0 type=0 storage=2 aux=0

;--- end.s
        .def entry
        .ref remote
entry:
        MOVE @remote+5,A0
        .end
        .ref late
late:
        NOP
        invalid_instruction

;--- eof.s
        .def entry
        .ref remote
entry:
        MOVE @remote+5,A0
