; RUN: llvm-mc -triple=tms340 -mcpu=tms34010 -show-encoding %s | FileCheck %s --check-prefix=ENC
; RUN: echo 20 f6 df f7 ee f7 ff f7 | llvm-mc -triple=tms340 -mcpu=tms34010 -disassemble --hex > %t
; RUN: FileCheck %s --check-prefix=DIS < %t
; RUN: llvm-mc -triple=tms340 -mcpu=tms34010 -show-encoding < %t | FileCheck %s --check-prefix=ENC
; RUN: llvm-mc -triple=tms340 -mcpu=tms34010 -show-inst %s | FileCheck %s --check-prefix=MC
; RUN: echo 20 f6 df f7 ee f7 ff f7 | llvm-mc -triple=tms340 -mcpu=tms34010 -disassemble --hex -show-inst | FileCheck %s --check-prefix=MC

; RUN: llvm-mc -triple=tms340 -mcpu=tms34020 -show-encoding %s | FileCheck %s --check-prefix=ENC
; RUN: echo 20 f6 df f7 ee f7 ff f7 | llvm-mc -triple=tms340 -mcpu=tms34020 -disassemble --hex > %t
; RUN: FileCheck %s --check-prefix=DIS < %t
; RUN: llvm-mc -triple=tms340 -mcpu=tms34020 -show-encoding < %t | FileCheck %s --check-prefix=ENC
; RUN: llvm-mc -triple=tms340 -mcpu=tms34020 -show-inst %s | FileCheck %s --check-prefix=MC
; RUN: echo 20 f6 df f7 ee f7 ff f7 | llvm-mc -triple=tms340 -mcpu=tms34020 -disassemble --hex -show-inst | FileCheck %s --check-prefix=MC

; ENC:      DRAV A1, A0{{.*}}encoding: [0x20,0xf6]
; ENC-NEXT: DRAV B14, B15{{.*}}encoding: [0xdf,0xf7]
; ENC-NEXT: DRAV SP, A14{{.*}}encoding: [0xee,0xf7]
; ENC-NEXT: DRAV B15, B15{{.*}}encoding: [0xff,0xf7]

; DIS:      DRAV A1, A0{{$}}
; DIS-NEXT: DRAV B14, B15{{$}}
; DIS-NEXT: DRAV SP, A14{{$}}
; DIS-NEXT: DRAV B15, B15{{$}}

; MC: DRAV B14, B15{{.*}}<MCInst #{{[0-9]+}} DRAVrr
; MC-NEXT: <MCOperand Reg:B15>
; MC-NEXT: <MCOperand Reg:B15>
; MC-NEXT: <MCOperand Reg:B14>>

        drav A1,a0
        DRAV B14,SP
        DRAV A15,A14
        DRAV B15,B15
