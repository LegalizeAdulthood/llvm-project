; RUN: llvm-mc -triple=tms340 -mcpu=tms34010 -filetype=obj %s -o %t10
; RUN: llvm-mc -triple=tms340 -mcpu=tms34020 -filetype=obj %s -o %t20
; RUN: %python %S/Inputs/print-ti-coff.py %t10 | FileCheck %s
; RUN: %python %S/Inputs/print-ti-coff.py %t20 | FileCheck %s

; CHECK:      .text paddr=0 vaddr=0 bits=32 raw=180
; CHECK-NEXT:   data 00030003
; CHECK-NEXT: .data paddr=0 vaddr=0 bits=16 raw=184
; CHECK-NEXT:   data 7856
; CHECK-NEXT: pixels paddr=0 vaddr=0 bits=32 raw=186
; CHECK-NEXT:   data 3412cdab
; CHECK-NEXT: pool paddr=0 vaddr=0 bits=32 raw=0 reloc=0/0 line=0/0 flags=0080
; CHECK-DAG:  pixel value=16 section=3 type=0 storage=2 aux=0
; CHECK-DAG:  scratch value=0 section=4 type=0 storage=2 aux=0
; CHECK-DAG:  next value=16 section=4 type=0 storage=2 aux=0

        .global pixel, scratch, next
        .text
        NOP
        .sect "pixels"
        .short 0x1234
scratch .usect "pool", 3
        .data
        .short 0x5678
        .sect "pixels"
        pixel:
        .short 0xabcd
next:   .usect "pool", 16, 1
        .text
        NOP
