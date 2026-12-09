; RUN: llvm-mc -triple=tms340 -mcpu=tms34010 -filetype=obj %s -o %t10
; RUN: llvm-mc -triple=tms340 -mcpu=tms34020 -filetype=obj %s -o %t20
; RUN: %python %S/Inputs/print-ti-coff.py %t10 | FileCheck %s --check-prefix=COFF
; RUN: %python %S/Inputs/print-ti-coff.py %t20 | FileCheck %s --check-prefix=COFF
; RUN: llvm-mc -triple=tms340 -mcpu=tms34010 -mattr=-ti-coff -filetype=obj %s -o %t10.elf
; RUN: llvm-mc -triple=tms340 -mcpu=tms34020 -mattr=-ti-coff -filetype=obj %s -o %t20.elf
; RUN: llvm-readobj --hex-dump=.data %t10.elf | FileCheck %s --check-prefix=ELF
; RUN: llvm-readobj --hex-dump=.data %t20.elf | FileCheck %s --check-prefix=ELF

; GSPA 5.01 uses an explicit binary fraction and byte alignment.
; COFF:      .data paddr=0 vaddr=0 bits=112
; COFF-NEXT:   data 0400005040050000000000001ac0
; COFF-DAG:  singleval value=8 section=2
; COFF-DAG:  doubleval value=48 section=2
; ELF: 0x00000000 040000a0 3f050000 00000000 04c0

        .text
        NOP
        .data
        .globl singleval, doubleval
        .byte 4
singleval: .float 1.25
        .byte 5
doubleval: .double -2.5
