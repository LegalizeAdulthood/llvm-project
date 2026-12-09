; RUN: llvm-mc -triple=tms340 -mcpu=tms34010 -show-encoding %s | FileCheck %s --check-prefix=ENC
; RUN: echo 20 e0 df e1 ee e3 1d e2 c0 e5 f4 e5 | llvm-mc -triple=tms340 -mcpu=tms34010 -disassemble --hex > %t
; RUN: FileCheck %s --check-prefix=DIS < %t
; RUN: llvm-mc -triple=tms340 -mcpu=tms34010 -show-encoding < %t | FileCheck %s --check-prefix=ENC
; RUN: llvm-mc -triple=tms340 -mcpu=tms34010 -show-inst %s | FileCheck %s --check-prefix=MC
; RUN: echo 20 e0 df e1 ee e3 1d e2 c0 e5 f4 e5 | llvm-mc -triple=tms340 -mcpu=tms34010 -disassemble --hex -show-inst | FileCheck %s --check-prefix=MC

; RUN: llvm-mc -triple=tms340 -mcpu=tms34020 -show-encoding %s | FileCheck %s --check-prefix=ENC
; RUN: echo 20 e0 df e1 ee e3 1d e2 c0 e5 f4 e5 | llvm-mc -triple=tms340 -mcpu=tms34020 -disassemble --hex > %t
; RUN: FileCheck %s --check-prefix=DIS < %t
; RUN: llvm-mc -triple=tms340 -mcpu=tms34020 -show-encoding < %t | FileCheck %s --check-prefix=ENC
; RUN: llvm-mc -triple=tms340 -mcpu=tms34020 -show-inst %s | FileCheck %s --check-prefix=MC
; RUN: echo 20 e0 df e1 ee e3 1d e2 c0 e5 f4 e5 | llvm-mc -triple=tms340 -mcpu=tms34020 -disassemble --hex -show-inst | FileCheck %s --check-prefix=MC

; ENC:      ADDXY A1, A0{{.*}}encoding: [0x20,0xe0]
; ENC-NEXT: ADDXY B14, B15{{.*}}encoding: [0xdf,0xe1]
; ENC-NEXT: SUBXY SP, A14{{.*}}encoding: [0xee,0xe3]
; ENC-NEXT: SUBXY B0, B13{{.*}}encoding: [0x1d,0xe2]
; ENC-NEXT: CMPXY A14, A0{{.*}}encoding: [0xc0,0xe5]
; ENC-NEXT: CMPXY B15, B4{{.*}}encoding: [0xf4,0xe5]

; DIS:      ADDXY A1, A0{{$}}
; DIS-NEXT: ADDXY B14, B15{{$}}
; DIS-NEXT: SUBXY SP, A14{{$}}
; DIS-NEXT: SUBXY B0, B13{{$}}
; DIS-NEXT: CMPXY A14, A0{{$}}
; DIS-NEXT: CMPXY B15, B4{{$}}

; MC: ADDXY A1, A0{{.*}}<MCInst #{{[0-9]+}} ADDXYrr
; MC-NEXT: <MCOperand Reg:A0>
; MC-NEXT: <MCOperand Reg:A0>
; MC-NEXT: <MCOperand Reg:A1>>
; MC: SUBXY B0, B13{{.*}}<MCInst #{{[0-9]+}} SUBXYrr
; MC-NEXT: <MCOperand Reg:B13>
; MC-NEXT: <MCOperand Reg:B13>
; MC-NEXT: <MCOperand Reg:B0>>
; MC: CMPXY B15, B4{{.*}}<MCInst #{{[0-9]+}} CMPXYrr
; MC-NEXT: <MCOperand Reg:B4>
; MC-NEXT: <MCOperand Reg:B15>>

        addxy A1,A0
        ADDXY B14,SP
        SUBXY A15,A14
        SUBXY B0,B13
        CMPXY A14,A0
        CMPXY B15,B4
