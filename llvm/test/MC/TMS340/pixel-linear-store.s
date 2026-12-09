; RUN: llvm-mc -triple=tms340 -mcpu=tms34010 -show-encoding %s | FileCheck %s --check-prefix=ENC
; RUN: echo 20 f8 d0 f9 e0 f9 1f f8 ff f9 | llvm-mc -triple=tms340 -mcpu=tms34010 -disassemble --hex > %t
; RUN: FileCheck %s --check-prefix=DIS < %t
; RUN: llvm-mc -triple=tms340 -mcpu=tms34010 -show-encoding < %t | FileCheck %s --check-prefix=ENC
; RUN: llvm-mc -triple=tms340 -mcpu=tms34010 -show-inst %s | FileCheck %s --check-prefix=MC
; RUN: echo 20 f8 d0 f9 e0 f9 1f f8 ff f9 | llvm-mc -triple=tms340 -mcpu=tms34010 -disassemble --hex -show-inst | FileCheck %s --check-prefix=MC

; RUN: llvm-mc -triple=tms340 -mcpu=tms34020 -show-encoding %s | FileCheck %s --check-prefix=ENC
; RUN: echo 20 f8 d0 f9 e0 f9 1f f8 ff f9 | llvm-mc -triple=tms340 -mcpu=tms34020 -disassemble --hex > %t
; RUN: FileCheck %s --check-prefix=DIS < %t
; RUN: llvm-mc -triple=tms340 -mcpu=tms34020 -show-encoding < %t | FileCheck %s --check-prefix=ENC
; RUN: llvm-mc -triple=tms340 -mcpu=tms34020 -show-inst %s | FileCheck %s --check-prefix=MC
; RUN: echo 20 f8 d0 f9 e0 f9 1f f8 ff f9 | llvm-mc -triple=tms340 -mcpu=tms34020 -disassemble --hex -show-inst | FileCheck %s --check-prefix=MC

; ENC:      PIXT A1, *A0{{.*}}encoding: [0x20,0xf8]
; ENC-NEXT: PIXT B14, *B0{{.*}}encoding: [0xd0,0xf9]
; ENC-NEXT: PIXT SP, *A0{{.*}}encoding: [0xe0,0xf9]
; ENC-NEXT: PIXT B0, *B15{{.*}}encoding: [0x1f,0xf8]
; ENC-NEXT: PIXT B15, *B15{{.*}}encoding: [0xff,0xf9]

; DIS:      PIXT A1, *A0{{$}}
; DIS-NEXT: PIXT B14, *B0{{$}}
; DIS-NEXT: PIXT SP, *A0{{$}}
; DIS-NEXT: PIXT B0, *B15{{$}}
; DIS-NEXT: PIXT B15, *B15{{$}}

; MC: PIXT B14, *B0{{.*}}<MCInst #{{[0-9]+}} PIXTrm
; MC-NEXT: <MCOperand Reg:B0>
; MC-NEXT: <MCOperand Reg:B14>>

        pixt A1,*A0
        PIXT B14,*B0
        PIXT A15,*A0
        PIXT B0,*SP
        PIXT B15,*B15
