; RUN: llvm-mc -triple=tms340 -mattr=+ti-coff -filetype=obj %s -o %t.obj
; RUN: %python %S/Inputs/print-ti-coff.py %t.obj | FileCheck %s
; RUN: not llvm-mc -triple=tms340 -mattr=+ti-coff -defsym=BAD=1 -filetype=obj %s -o %t.err 2>&1 | FileCheck %s --check-prefix=ERR

; TI GSPA 5.01 emits R_OCRLONG for CMPI and SUBI with a symbolic
; long operand. The initial field holds the one's complement of the
; addend. For target=0x2000 the patched fields are 0xffffdfef and
; 0xffffe00f respectively.
; CHECK:      .text paddr=0 vaddr=0 bits=96 raw=60 reloc=72/2
; CHECK-NEXT:   data 600befffffff120d0f000000
; CHECK-NEXT:   reloc address=16 symbol=[[TGT:[0-9]+]] reserved=0 type=0018
; CHECK-NEXT:   reloc address=64 symbol=[[TGT]] reserved=0 type=0018
; CHECK:      symbol [[TGT]] target value=0 section=0 type=0 storage=2 aux=0
; ERR: error: symbolic immediate requires L

        .globl target
        CMPI target+16, A0, L
        SUBI target-16, B2
        .ifdef BAD
        CMPI target, A0, W
        .endif
