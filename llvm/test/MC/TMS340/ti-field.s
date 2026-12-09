; RUN: split-file %s %t
; RUN: llvm-mc -triple=tms340 -mcpu=tms34010 -filetype=obj %t/data.s -o %t/10.obj
; RUN: llvm-mc -triple=tms340 -mcpu=tms34020 -filetype=obj %t/data.s -o %t/20.obj
; RUN: %python %S/Inputs/print-ti-coff.py %t/10.obj | FileCheck %s
; RUN: %python %S/Inputs/print-ti-coff.py %t/20.obj | FileCheck %s
; RUN: llvm-mc -triple=tms340 -filetype=obj -verify %t/bad.s -o %t/bad.obj

; CHECK:      .data paddr=0 vaddr=0 bits=80
; CHECK-NEXT:   data bc8a0400a83f00000000
; CHECK-NEXT:   reloc address=43 {{.*}} type=0011
; CHECK:      other paddr=0 vaddr=0 bits=16
; CHECK-NEXT:   data 0900
; CHECK-DAG:  cross value=14 section=2
; CHECK-DAG:  remote_field value=43 section=2
; CHECK-DAG:  next value=75 section=2

;--- data.s
        .text
        NOP
        .data
        .ref ext
        .global cross, remote_field, next
        .field 0xabc,14
cross:  .field 18,5
        .space 16
        .field 245,8
        .sect "other"
        .field 9,4
        .data
remote_field .field ext+7
next:
        .field 0,1

;--- bad.s
        .field 1,0 ; expected-error {{TI field size must be between 1 and 32 bits}}
        .field 1,33 ; expected-error {{TI field size must be between 1 and 32 bits}}
        .field 8,2 ; expected-error {{TI field value does not fit in the specified width}}
        .field ext,16 ; expected-error {{relocatable TI fields require a width of 32 bits}}
