; RUN: llvm-mc -triple=tms340 -mattr=+ti-coff -filetype=obj %s -o %t.obj
; RUN: %python %S/Inputs/print-ti-coff.py %t.obj | FileCheck %s

; CHECK:      magic=0090 sections=1 timestamp=0 symbols=66 count=8 optional=0 flags=0110
; CHECK:      symbol 0 .file value=0 section=-2 type=0 storage=103 aux=1
; CHECK-NEXT:   aux 6c61796f75742e7300000000000000000000
; CHECK-NEXT: symbol 2 .text value=0 section=1 type=0 storage=3 aux=1
; CHECK-NEXT:   aux 300000000000000000000000000000000000
; CHECK-DAG:  symbol {{[0-9]+}} local value=16 section=1 type=0 storage=3 aux=0
; CHECK-DAG:  symbol {{[0-9]+}} exported value=32 section=1 type=0 storage=2 aux=0
; CHECK-DAG:  symbol {{[0-9]+}} missing_name value=0 section=0 type=0 storage=2 aux=0
; CHECK-DAG:  symbol {{[0-9]+}} constant value=13 section=-1 type=0 storage=2 aux=0
; CHECK:      strings size=17 data=6d697373696e675f6e616d6500
; CHECK-NEXT: file size=227

        .file "layout.s"
        .globl exported, missing_name, constant
        .set constant, 13
        NOP
local:
        NOP
exported:
        NOP
