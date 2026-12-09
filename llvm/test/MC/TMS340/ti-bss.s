; RUN: llvm-mc -triple=tms340 -mcpu=tms34010 -filetype=obj %s -o %t.10.obj
; RUN: llvm-mc -triple=tms340 -mcpu=tms34020 -filetype=obj %s -o %t.20.obj
; RUN: %python %S/Inputs/print-ti-coff.py %t.10.obj | FileCheck %s
; RUN: %python %S/Inputs/print-ti-coff.py %t.20.obj | FileCheck %s
; RUN: llvm-mc -triple=tms340 -filetype=obj %S/Inputs/ti-bss-ref.s -o %t.ref
; RUN: %python %S/Inputs/print-ti-coff.py %t.ref | FileCheck %s --check-prefix=REF

; CHECK:      .text paddr=0 vaddr=0 bits=32 raw=100
; CHECK-NEXT:   data 00030003
; CHECK-NEXT: .bss paddr=0 vaddr=0 bits=32 raw=0 reloc=0/0 line=0/0 flags=0080
; CHECK-DAG:  head value=0 section=2 type=0 storage=2
; CHECK-DAG:  packed value=3 section=2 type=0 storage=2
; CHECK-DAG:  aligned value=16 section=2 type=0 storage=2
; REF:       .text paddr=0 vaddr=0 bits=48 raw=60 reloc=66/1
; REF-NEXT:    data a00500000000
; REF-NEXT:    reloc address=16 symbol=[[REF:[0-9]+]] reserved=0 type=0011
; REF:       symbol [[REF]] packed value=0 section=0 type=0 storage=2

        .global head, packed, aligned
        NOP
        .bss head, 3
        .bss packed, 6
        .bss aligned, 9, 16
        NOP
