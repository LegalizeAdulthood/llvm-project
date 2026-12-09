; RUN: split-file %s %t
; RUN: llvm-mc -triple=tms340 -mcpu=tms34010 -filetype=obj %t/start.s -o %t/start.obj
; RUN: %python %S/Inputs/print-ti-coff.py %t/start.obj | FileCheck %s --check-prefix=STARTOBJ
; RUN: llvm-mc -triple=tms340 -mcpu=tms34020 -filetype=obj %t/data.s -o %t/data.obj
; RUN: %python %S/Inputs/print-ti-coff.py %t/data.obj | FileCheck %s --check-prefix=DATAOBJ

; STARTOBJ:      .text paddr=0 vaddr=0 bits=272 {{.*}} reloc={{[0-9]+}}/5
; STARTOBJ:      reloc address=32 symbol=[[ROUTINE:[0-9]+]] reserved=0 type=0011
; STARTOBJ-NEXT: reloc address=80 symbol=[[ROUTINE]] reserved=0 type=0019
; STARTOBJ-NEXT: reloc address=112 symbol=[[PIXELS:[0-9]+]] reserved=0 type=0011
; STARTOBJ-NEXT: reloc address=160 symbol=[[SCRATCH:[0-9]+]] reserved=0 type=0011
; STARTOBJ-NEXT: reloc address=208 symbol=[[FLAG:[0-9]+]] reserved=0 type=0011
; STARTOBJ-DAG:  symbol [[ROUTINE]] ROUTINE value=0 section=0
; STARTOBJ-DAG:  symbol [[PIXELS]] PIXELS value=0 section=0
; STARTOBJ-DAG:  symbol [[SCRATCH]] SCRATCH value=0 section=0
; STARTOBJ-DAG:  symbol [[FLAG]] FLAG value=0 section=0
; STARTOBJ-DAG:  START value=16 section=1

; DATAOBJ:      .data paddr=0 vaddr=0 bits=32
; DATAOBJ-NEXT:   data 34127856
; DATAOBJ:      .bss paddr=0 vaddr=0 bits=32 raw=0 reloc=0/0
; DATAOBJ-NEXT: vectors paddr=0 vaddr=0 bits=32
; DATAOBJ-NEXT:   data 10000000
; DATAOBJ-NEXT:   reloc address=0 {{.*}} type=0011
; DATAOBJ-DAG:  PIXELS value=0 section=2
; DATAOBJ-DAG:  FLAG value=0 section=3
; DATAOBJ-DAG:  SCRATCH value=16 section=3

;--- start.s
        .def START
        .ref ROUTINE, PIXELS, SCRATCH, FLAG
        .text
        NOP
START:
        CALLA ROUTINE
        CALLR ROUTINE+16
        MOVE @PIXELS+16,A1
        MOVE @SCRATCH+1,A2
        MOVE @FLAG+2,A3
        DINT
        RETS
        .end

;--- routine.s
        .def ROUTINE
        .text
ROUTINE:
        FILL L
        RETS
        .end

;--- data.s
        .global PIXELS, FLAG, SCRATCH, VECTOR
        .ref ROUTINE
        .data
PIXELS  .word 1234h,5678h
        .bss FLAG,3
        .bss SCRATCH,16,1
        .sect "vectors"
VECTOR  .long ROUTINE+16
        .end

;--- dupe.s
        .def ROUTINE
ROUTINE:
        NOP
        .end

;--- unused.s
        .def UNUSED
UNUSED:
        NOP
        .end

;--- overflow.s
        .text
        CALLR FARFUNC
        .sect "far"
        .def FARFUNC
FARFUNC:
        RETS
        .end

;--- layout.cmd
MEMORY
{
  ROM     : origin = 01000h, length = 0200h
  RAM     : origin = 02000h, length = 0100h
  VECTORS : origin = 02100h, length = 0100h
  ZERO    : origin = 03000h, length = 0100h
}

SECTIONS
{
  .text   : {} > ROM
  .data   : {} > RAM
  vectors : {} > VECTORS
  .bss    : {} > ZERO
}

;--- overflow.cmd
MEMORY
{
  NEAR : origin = 01000h, length = 0100h
  FAR  : origin = 090000h, length = 0100h
}

SECTIONS
{
  .text : {} > NEAR
  far   : {} > FAR
}
