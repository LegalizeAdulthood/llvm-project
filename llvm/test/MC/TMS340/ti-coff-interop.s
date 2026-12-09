; RUN: llvm-mc -triple=tms340 -mcpu=tms34010 -filetype=obj %s -o %t.10.obj
; RUN: llvm-mc -triple=tms340 -mcpu=tms34020 -filetype=obj %s -o %t.20.obj
; RUN: %python %S/Inputs/print-ti-coff.py %t.10.obj | FileCheck %s -DCPU=10
; RUN: %python %S/Inputs/print-ti-coff.py %t.20.obj | FileCheck %s -DCPU=20

; GSPA 5.01 (-v10 and -v20) reference bytes and relocation sites.
; The linker places the provider's EXT at 0x1090 and DAT at 0x2020
; with .text at 0x1000 and .data at 0x2000.
; CHECK:      magic=0090 sections=2 timestamp=0 symbols=162 count=7 optional=0 flags=01[[CPU]]
; CHECK-NEXT: .text paddr=0 vaddr=0 bits=144 raw=100 reloc=122/3 line=0/0 flags=0420
; CHECK-NEXT:   data 00035f0d000000003f0dfaff600befffffff
; CHECK-NEXT:   reloc address=32 symbol=[[EXT:[0-9]+]] reserved=0 type=0011
; CHECK-NEXT:   reloc address=80 symbol=[[EXT]] reserved=0 type=0019
; CHECK-NEXT:   reloc address=112 symbol=[[DAT:[0-9]+]] reserved=0 type=0018
; CHECK-NEXT: .data paddr=0 vaddr=0 bits=32 raw=118 reloc=152/1 line=0/0 flags=0040
; CHECK-NEXT:   data 10000000
; CHECK-NEXT:   reloc address=0 symbol=[[DAT]] reserved=0 type=0011
; CHECK-DAG:  symbol [[EXT]] EXT value=0 section=0 type=0 storage=2 aux=0
; CHECK-DAG:  symbol [[DAT]] DAT value=0 section=0 type=0 storage=2 aux=0

        .globl START, EXT, DAT
        .text
START:
        NOP
        CALLA EXT
        CALLR EXT
        CMPI DAT+16, A0, L
        .data
        .long DAT+16
