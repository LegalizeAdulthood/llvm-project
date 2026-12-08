; RUN: llvm-mc -triple=tms340 -mcpu=tms34010 -show-encoding %s | FileCheck %s --check-prefix=ENC
; RUN: echo 22 8c bc 8d f4 8d 7f 8c 43 8e 37 8e 0f 8e ff 8f 85 9c 19 9d f1 9d e0 9d \
; RUN:   | llvm-mc -triple=tms340 -mcpu=tms34010 -disassemble --hex > %t
; RUN: FileCheck %s --check-prefix=DIS < %t
; RUN: llvm-mc -triple=tms340 -mcpu=tms34010 -show-encoding < %t | FileCheck %s --check-prefix=ENC

; RUN: llvm-mc -triple=tms340 -mcpu=tms34020 -show-encoding %s | FileCheck %s --check-prefix=ENC
; RUN: echo 22 8c bc 8d f4 8d 7f 8c 43 8e 37 8e 0f 8e ff 8f 85 9c 19 9d f1 9d e0 9d \
; RUN:   | llvm-mc -triple=tms340 -mcpu=tms34020 -disassemble --hex > %t
; RUN: FileCheck %s --check-prefix=DIS < %t
; RUN: llvm-mc -triple=tms340 -mcpu=tms34020 -show-encoding < %t | FileCheck %s --check-prefix=ENC

; RUN: llvm-mc -triple=tms340 -show-inst %s | FileCheck %s --check-prefix=MC
; RUN: echo 22 8c 43 8e 19 9d | llvm-mc -triple=tms340 -disassemble --hex \
; RUN:   -show-inst | FileCheck %s --check-prefix=MC

; MC:      MOVB A1, *A2{{.*}}<MCInst #{{[0-9]+}} MOVBrm
; MC-NEXT: <MCOperand Reg:A2>
; MC-NEXT: <MCOperand Reg:A1>>
; MC:      MOVB *A2, A3{{.*}}<MCInst #{{[0-9]+}} MOVBmr
; MC-NEXT: <MCOperand Reg:A3>
; MC-NEXT: <MCOperand Reg:A2>>
; MC:      MOVB *B8, *B9{{.*}}<MCInst #{{[0-9]+}} MOVBmm
; MC-NEXT: <MCOperand Reg:B9>
; MC-NEXT: <MCOperand Reg:B8>>

; The TI diagrams use SSSS R DDDD in the low nine bits of each word.
; The three base words are 8C00h, 8E00h, and 9C00h.

; ENC:      MOVB A1, *A2{{.*}}encoding: [0x22,0x8c]
; ENC-NEXT: MOVB B13, *B12{{.*}}encoding: [0xbc,0x8d]
; ENC-NEXT: MOVB B15, *B4{{.*}}encoding: [0xf4,0x8d]
; ENC-NEXT: MOVB B3, *B15{{.*}}encoding: [0x7f,0x8c]
; ENC-NEXT: MOVB *A2, A3{{.*}}encoding: [0x43,0x8e]
; ENC-NEXT: MOVB *B1, B7{{.*}}encoding: [0x37,0x8e]
; ENC-NEXT: MOVB *A0, SP{{.*}}encoding: [0x0f,0x8e]
; ENC-NEXT: MOVB *B15, B15{{.*}}encoding: [0xff,0x8f]
; ENC-NEXT: MOVB *A4, *A5{{.*}}encoding: [0x85,0x9c]
; ENC-NEXT: MOVB *B8, *B9{{.*}}encoding: [0x19,0x9d]
; ENC-NEXT: MOVB *B15, *B1{{.*}}encoding: [0xf1,0x9d]
; ENC-NEXT: MOVB *SP, *A0{{.*}}encoding: [0xe0,0x9d]

; DIS:      MOVB A1, *A2{{$}}
; DIS-NEXT: MOVB B13, *B12{{$}}
; DIS-NEXT: MOVB B15, *B4{{$}}
; DIS-NEXT: MOVB B3, *B15{{$}}
; DIS-NEXT: MOVB *A2, A3{{$}}
; DIS-NEXT: MOVB *B1, B7{{$}}
; DIS-NEXT: MOVB *A0, SP{{$}}
; DIS-NEXT: MOVB *B15, B15{{$}}
; DIS-NEXT: MOVB *A4, *A5{{$}}
; DIS-NEXT: MOVB *B8, *B9{{$}}
; DIS-NEXT: MOVB *B15, *B1{{$}}
; DIS-NEXT: MOVB *SP, *A0{{$}}

        MOVB A1, *A2
        movb b13, * b12
        MOVB SP, *B4
        MOVB B3, *SP
        MOVB *A2, A3
        MOVB *B1, B7
        MOVB *A0, A15
        MOVB *B15, B15
        MOVB *A4, *A5
        MOVB *B8, *B9
        MOVB *SP, *B1
        MOVB *A15, *A0
