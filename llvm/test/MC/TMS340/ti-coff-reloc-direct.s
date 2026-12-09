; RUN: llvm-mc -triple=tms340 -mattr=+ti-coff -filetype=obj %s -o %t.obj
; RUN: %python %S/Inputs/print-ti-coff.py %t.obj | FileCheck %s

; .text begins at byte 100. CALLA's patch is after its opcode, at bit
; offset 16. local points to byte 6 in .text, so its bit value is 48.
; CHECK:      .text paddr=0 vaddr=0 bits=96 raw=100 reloc=118/2
; CHECK-NEXT:   data 5f0d00000000000340000000
; CHECK-NEXT:   reloc address=16 symbol=[[CALLEE:[0-9]+]] reserved=0 type=0011
; CHECK-NEXT:   reloc address=64 symbol=65535 reserved=0 type=0011
; CHECK-NEXT: .data paddr=0 vaddr=0 bits=48 raw=112 reloc=138/2
; CHECK-NEXT:   data feff20000000
; CHECK-NEXT:   reloc address=0 symbol=[[EXTERNAL:[0-9]+]] reserved=0 type=0010
; CHECK-NEXT:   reloc address=16 symbol=[[EXTERNAL]] reserved=0 type=0011
; CHECK-DAG:  symbol [[CALLEE]] callee value=0 section=0 type=0 storage=2 aux=0
; CHECK-DAG:  symbol [[EXTERNAL]] external value=0 section=0 type=0 storage=2 aux=0

        .globl callee, external
        CALLA callee
local:
        NOP
        .long local+16
        .data
        .short external-2
        .long external+32
