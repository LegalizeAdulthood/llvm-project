; RUN: llvm-mc -triple=tms340 -mcpu=tms34010 -filetype=obj %s -o %t.10
; RUN: llvm-mc -triple=tms340 -mcpu=tms34020 -filetype=obj %s -o %t.20
; RUN: %python %S/Inputs/print-ti-coff.py %t.10 | FileCheck %s
; RUN: %python %S/Inputs/print-ti-coff.py %t.20 | FileCheck %s

; CHECK:      .text paddr=0 vaddr=0 bits=96
; CHECK-NEXT:   data 60185005800500000000ffc0
; CHECK:      symbol 0 .file value=0 section=-2 type=0 storage=103 aux=1
; CHECK-NEXT:   aux 706978656c2e730000000000000000000000
; CHECK-DAG:  START value=0 section=1 type=0 storage=2
; CHECK-DAG:  PIXEL value=0 section=2 type=0 storage=2

        .file "src\pixel.s"
        .def START, PIXEL
        .text
START:
        MOVK 3,A0
        SETF 16,0,0
        MOVE A0,@PIXEL,0
DONE:
        JRUC DONE
        .data
PIXEL:  .word 0
        .end
