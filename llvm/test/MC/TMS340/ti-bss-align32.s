; RUN: llvm-mc -triple=tms340 -filetype=obj %s -o %t
; RUN: %python %S/Inputs/print-ti-coff.py %t | FileCheck %s

; GSPA 5.01 pads the 16-bit reservation to a 32-bit boundary.
; CHECK: .bss paddr=0 vaddr=0 bits=64 raw=0 reloc=0/0 line=0/0 flags=0580
; CHECK-DAG: first value=0 section=2 type=0 storage=2
; CHECK-DAG: wide value=32 section=2 type=0 storage=2

        .global first, wide
        .bss first, 16
        .bss wide, 32, 32
