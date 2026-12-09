; RUN: llvm-mc -triple=tms340 -mcpu=tms34010 -show-encoding %s | FileCheck %s --check-prefix=ENC
; RUN: echo 20 fa d0 fb fe fb 01 fc e0 fd 7f fc | llvm-mc -triple=tms340 -mcpu=tms34010 -disassemble --hex > %t
; RUN: FileCheck %s --check-prefix=DIS < %t
; RUN: llvm-mc -triple=tms340 -mcpu=tms34010 -show-encoding < %t | FileCheck %s --check-prefix=ENC
; RUN: llvm-mc -triple=tms340 -mcpu=tms34010 -show-inst %s | FileCheck %s --check-prefix=MC
; RUN: echo 20 fa d0 fb fe fb 01 fc e0 fd 7f fc | llvm-mc -triple=tms340 -mcpu=tms34010 -disassemble --hex -show-inst | FileCheck %s --check-prefix=MC

; RUN: llvm-mc -triple=tms340 -mcpu=tms34020 -show-encoding %s | FileCheck %s --check-prefix=ENC
; RUN: echo 20 fa d0 fb fe fb 01 fc e0 fd 7f fc | llvm-mc -triple=tms340 -mcpu=tms34020 -disassemble --hex > %t
; RUN: FileCheck %s --check-prefix=DIS < %t
; RUN: llvm-mc -triple=tms340 -mcpu=tms34020 -show-encoding < %t | FileCheck %s --check-prefix=ENC
; RUN: llvm-mc -triple=tms340 -mcpu=tms34020 -show-inst %s | FileCheck %s --check-prefix=MC
; RUN: echo 20 fa d0 fb fe fb 01 fc e0 fd 7f fc | llvm-mc -triple=tms340 -mcpu=tms34020 -disassemble --hex -show-inst | FileCheck %s --check-prefix=MC

; ENC:      PIXT *A1, A0{{.*}}encoding: [0x20,0xfa]
; ENC-NEXT: PIXT *B14, B0{{.*}}encoding: [0xd0,0xfb]
; ENC-NEXT: PIXT *B15, B14{{.*}}encoding: [0xfe,0xfb]
; ENC-NEXT: PIXT *A0, *A1{{.*}}encoding: [0x01,0xfc]
; ENC-NEXT: PIXT *SP, *A0{{.*}}encoding: [0xe0,0xfd]
; ENC-NEXT: PIXT *B3, *B15{{.*}}encoding: [0x7f,0xfc]

; DIS:      PIXT *A1, A0{{$}}
; DIS-NEXT: PIXT *B14, B0{{$}}
; DIS-NEXT: PIXT *B15, B14{{$}}
; DIS-NEXT: PIXT *A0, *A1{{$}}
; DIS-NEXT: PIXT *SP, *A0{{$}}
; DIS-NEXT: PIXT *B3, *B15{{$}}

; MC: PIXT *B14, B0{{.*}}<MCInst #{{[0-9]+}} PIXTmr
; MC-NEXT: <MCOperand Reg:B0>
; MC-NEXT: <MCOperand Reg:B14>>
; MC: PIXT *A0, *A1{{.*}}<MCInst #{{[0-9]+}} PIXTmm
; MC-NEXT: <MCOperand Reg:A1>
; MC-NEXT: <MCOperand Reg:A0>>

        PIXT *a1,A0
        PIXT *B14,B0
        PIXT *SP,B14
        PIXT *A0,*A1
        PIXT *A15,*A0
        PIXT *B3,*SP
