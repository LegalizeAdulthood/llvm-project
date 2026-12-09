; RUN: llvm-mc -triple=tms340 -mcpu=tms34010 -show-encoding %s | FileCheck %s --check-prefix=ENC
; RUN: echo 20 f0 d0 f1 1f f0 ee f1 ff f1 | llvm-mc -triple=tms340 -mcpu=tms34010 -disassemble --hex > %t
; RUN: FileCheck %s --check-prefix=DIS < %t
; RUN: llvm-mc -triple=tms340 -mcpu=tms34010 -show-encoding < %t | FileCheck %s --check-prefix=ENC
; RUN: llvm-mc -triple=tms340 -mcpu=tms34010 -show-inst %s | FileCheck %s --check-prefix=MC
; RUN: echo 20 f0 d0 f1 1f f0 ee f1 ff f1 | llvm-mc -triple=tms340 -mcpu=tms34010 -disassemble --hex -show-inst | FileCheck %s --check-prefix=MC

; RUN: llvm-mc -triple=tms340 -mcpu=tms34020 -show-encoding %s | FileCheck %s --check-prefix=ENC
; RUN: echo 20 f0 d0 f1 1f f0 ee f1 ff f1 | llvm-mc -triple=tms340 -mcpu=tms34020 -disassemble --hex > %t
; RUN: FileCheck %s --check-prefix=DIS < %t
; RUN: llvm-mc -triple=tms340 -mcpu=tms34020 -show-encoding < %t | FileCheck %s --check-prefix=ENC
; RUN: llvm-mc -triple=tms340 -mcpu=tms34020 -show-inst %s | FileCheck %s --check-prefix=MC
; RUN: echo 20 f0 d0 f1 1f f0 ee f1 ff f1 | llvm-mc -triple=tms340 -mcpu=tms34020 -disassemble --hex -show-inst | FileCheck %s --check-prefix=MC

; ENC:      PIXT A1, *A0.XY{{.*}}encoding: [0x20,0xf0]
; ENC-NEXT: PIXT B14, *B0.XY{{.*}}encoding: [0xd0,0xf1]
; ENC-NEXT: PIXT B0, *B15.XY{{.*}}encoding: [0x1f,0xf0]
; ENC-NEXT: PIXT SP, *A14.XY{{.*}}encoding: [0xee,0xf1]
; ENC-NEXT: PIXT B15, *B15.XY{{.*}}encoding: [0xff,0xf1]

; DIS:      PIXT A1, *A0.XY{{$}}
; DIS-NEXT: PIXT B14, *B0.XY{{$}}
; DIS-NEXT: PIXT B0, *B15.XY{{$}}
; DIS-NEXT: PIXT SP, *A14.XY{{$}}
; DIS-NEXT: PIXT B15, *B15.XY{{$}}

; MC: PIXT B0, *B15.XY{{.*}}<MCInst #{{[0-9]+}} PIXTrxy
; MC-NEXT: <MCOperand Reg:B15>
; MC-NEXT: <MCOperand Reg:B0>>

        pixt A1,*a0.xy
        PIXT B14,*B0.XY
        PIXT B0,*sp.xy
        PIXT SP,*A14.XY
        PIXT B15,*B15.XY
