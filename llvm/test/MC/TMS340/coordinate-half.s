; RUN: llvm-mc -triple=tms340 -mcpu=tms34010 -show-encoding %s | FileCheck %s --check-prefix=ENC
; RUN: echo 01 ec d0 ed cf ef f2 ef ff ed 00 ee | llvm-mc -triple=tms340 -mcpu=tms34010 -disassemble --hex > %t
; RUN: FileCheck %s --check-prefix=DIS < %t
; RUN: llvm-mc -triple=tms340 -mcpu=tms34010 -show-encoding < %t | FileCheck %s --check-prefix=ENC
; RUN: llvm-mc -triple=tms340 -mcpu=tms34010 -show-inst %s | FileCheck %s --check-prefix=MC
; RUN: echo 01 ec d0 ed cf ef f2 ef ff ed 00 ee | llvm-mc -triple=tms340 -mcpu=tms34010 -disassemble --hex -show-inst | FileCheck %s --check-prefix=MC

; RUN: llvm-mc -triple=tms340 -mcpu=tms34020 -show-encoding %s | FileCheck %s --check-prefix=ENC
; RUN: echo 01 ec d0 ed cf ef f2 ef ff ed 00 ee | llvm-mc -triple=tms340 -mcpu=tms34020 -disassemble --hex > %t
; RUN: FileCheck %s --check-prefix=DIS < %t
; RUN: llvm-mc -triple=tms340 -mcpu=tms34020 -show-encoding < %t | FileCheck %s --check-prefix=ENC
; RUN: llvm-mc -triple=tms340 -mcpu=tms34020 -show-inst %s | FileCheck %s --check-prefix=MC
; RUN: echo 01 ec d0 ed cf ef f2 ef ff ed 00 ee | llvm-mc -triple=tms340 -mcpu=tms34020 -disassemble --hex -show-inst | FileCheck %s --check-prefix=MC

; ENC:      MOVX A0, A1{{.*}}encoding: [0x01,0xec]
; ENC-NEXT: MOVX B14, B0{{.*}}encoding: [0xd0,0xed]
; ENC-NEXT: MOVY A14, SP{{.*}}encoding: [0xcf,0xef]
; ENC-NEXT: MOVY B15, B2{{.*}}encoding: [0xf2,0xef]
; ENC-NEXT: MOVX B15, B15{{.*}}encoding: [0xff,0xed]
; ENC-NEXT: MOVY A0, A0{{.*}}encoding: [0x00,0xee]

; DIS:      MOVX A0, A1{{$}}
; DIS-NEXT: MOVX B14, B0{{$}}
; DIS-NEXT: MOVY A14, SP{{$}}
; DIS-NEXT: MOVY B15, B2{{$}}
; DIS-NEXT: MOVX B15, B15{{$}}
; DIS-NEXT: MOVY A0, A0{{$}}

; MC: MOVX A0, A1{{.*}}<MCInst #{{[0-9]+}} MOVXrr
; MC-NEXT: <MCOperand Reg:A1>
; MC-NEXT: <MCOperand Reg:A1>
; MC-NEXT: <MCOperand Reg:A0>>
; MC: MOVY B15, B2{{.*}}<MCInst #{{[0-9]+}} MOVYrr
; MC-NEXT: <MCOperand Reg:B2>
; MC-NEXT: <MCOperand Reg:B2>
; MC-NEXT: <MCOperand Reg:B15>>

        movx A0,a1
        MOVX B14,B0
        MOVY A14,A15
        MOVY SP,B2
        MOVX B15,B15
        MOVY A0,A0
