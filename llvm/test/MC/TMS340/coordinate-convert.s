; RUN: llvm-mc -triple=tms340 -mcpu=tms34010 -show-encoding %s | FileCheck %s --check-prefix=ENC
; RUN: echo 01 e8 d0 e9 e4 e9 1f e8 | llvm-mc -triple=tms340 -mcpu=tms34010 -disassemble --hex > %t
; RUN: FileCheck %s --check-prefix=DIS < %t
; RUN: llvm-mc -triple=tms340 -mcpu=tms34010 -show-encoding < %t | FileCheck %s --check-prefix=ENC
; RUN: llvm-mc -triple=tms340 -mcpu=tms34010 -show-inst %s | FileCheck %s --check-prefix=MC
; RUN: echo 01 e8 d0 e9 e4 e9 1f e8 | llvm-mc -triple=tms340 -mcpu=tms34010 -disassemble --hex -show-inst | FileCheck %s --check-prefix=MC

; RUN: llvm-mc -triple=tms340 -mcpu=tms34020 -show-encoding %s | FileCheck %s --check-prefix=ENC
; RUN: echo 01 e8 d0 e9 e4 e9 1f e8 | llvm-mc -triple=tms340 -mcpu=tms34020 -disassemble --hex > %t
; RUN: FileCheck %s --check-prefix=DIS < %t
; RUN: llvm-mc -triple=tms340 -mcpu=tms34020 -show-encoding < %t | FileCheck %s --check-prefix=ENC
; RUN: llvm-mc -triple=tms340 -mcpu=tms34020 -show-inst %s | FileCheck %s --check-prefix=MC
; RUN: echo 01 e8 d0 e9 e4 e9 1f e8 | llvm-mc -triple=tms340 -mcpu=tms34020 -disassemble --hex -show-inst | FileCheck %s --check-prefix=MC

; ENC:      CVXYL A0, A1{{.*}}encoding: [0x01,0xe8]
; ENC-NEXT: CVXYL B14, B0{{.*}}encoding: [0xd0,0xe9]
; ENC-NEXT: CVXYL SP, A4{{.*}}encoding: [0xe4,0xe9]
; ENC-NEXT: CVXYL B0, B15{{.*}}encoding: [0x1f,0xe8]

; DIS:      CVXYL A0, A1{{$}}
; DIS-NEXT: CVXYL B14, B0{{$}}
; DIS-NEXT: CVXYL SP, A4{{$}}
; DIS-NEXT: CVXYL B0, B15{{$}}

; MC: CVXYL B14, B0{{.*}}<MCInst #{{[0-9]+}} CVXYLrr
; MC-NEXT: <MCOperand Reg:B0>
; MC-NEXT: <MCOperand Reg:B14>>

        cvxyl A0,A1
        CVXYL B14,B0
        CVXYL A15,A4
        CVXYL B0,SP
