; RUN: llvm-mc -triple=tms340 -mattr=+ti-coff -filetype=obj %s -o %t.obj
; RUN: %python %S/Inputs/print-ti-coff.py %t.obj | FileCheck %s
; RUN: not llvm-mc -triple=tms340 -mattr=+ti-coff -defsym=BAD=1 -filetype=obj %s -o %t.err 2>&1 | FileCheck %s --check-prefix=ERR

; The first CALLR's PC' is bit 32. Its addend is 16 bits, so the field
; initially contains -1 word. The short external JR needs a long field.
; CHECK:      .text paddr=0 vaddr=0 bits=144 raw=60 reloc=78/2
; CHECK-NEXT:   data 3f0dffff3f0d010000033f0df9ff00c0f7ff
; CHECK-NEXT:   reloc address=16 symbol=[[TGT:[0-9]+]] reserved=0 type=0019
; CHECK-NEXT:   reloc address=128 symbol=[[TGT]] reserved=0 type=0019
; CHECK:      symbol [[TGT]] target value=0 section=0 type=0 storage=2 aux=0
; ERR: error: relative jump target must be defined in the same section
; ERR: error: branch target must be aligned to 16 bits

        .globl target
back:
        CALLR target+16
        CALLR forward
        NOP
forward:
        CALLR back
        JRUC target
        .ifdef BAD
        DSJS A0, target
        CALLR target+1
        .endif
