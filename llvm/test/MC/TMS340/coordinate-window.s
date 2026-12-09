; RUN: llvm-mc -triple=tms340 -mcpu=tms34010 -show-encoding %s | FileCheck %s --check-prefix=ENC
; RUN: echo 20 e6 b6 e6 cf e7 fe e7 | llvm-mc -triple=tms340 -mcpu=tms34010 -disassemble --hex > %t
; RUN: FileCheck %s --check-prefix=DIS < %t
; RUN: llvm-mc -triple=tms340 -mcpu=tms34010 -show-encoding < %t | FileCheck %s --check-prefix=ENC
; RUN: llvm-mc -triple=tms340 -mcpu=tms34010 -show-inst %s | FileCheck %s --check-prefix=MC
; RUN: echo 20 e6 b6 e6 cf e7 fe e7 | llvm-mc -triple=tms340 -mcpu=tms34010 -disassemble --hex -show-inst | FileCheck %s --check-prefix=MC

; RUN: llvm-mc -triple=tms340 -mcpu=tms34020 -show-encoding %s | FileCheck %s --check-prefix=ENC
; RUN: echo 20 e6 b6 e6 cf e7 fe e7 | llvm-mc -triple=tms340 -mcpu=tms34020 -disassemble --hex > %t
; RUN: FileCheck %s --check-prefix=DIS < %t
; RUN: llvm-mc -triple=tms340 -mcpu=tms34020 -show-encoding < %t | FileCheck %s --check-prefix=ENC
; RUN: llvm-mc -triple=tms340 -mcpu=tms34020 -show-inst %s | FileCheck %s --check-prefix=MC
; RUN: echo 20 e6 b6 e6 cf e7 fe e7 | llvm-mc -triple=tms340 -mcpu=tms34020 -disassemble --hex -show-inst | FileCheck %s --check-prefix=MC

; ENC:      CPW A1, A0{{.*}}encoding: [0x20,0xe6]
; ENC-NEXT: CPW B5, B6{{.*}}encoding: [0xb6,0xe6]
; ENC-NEXT: CPW A14, SP{{.*}}encoding: [0xcf,0xe7]
; ENC-NEXT: CPW B15, B14{{.*}}encoding: [0xfe,0xe7]

; DIS:      CPW A1, A0{{$}}
; DIS-NEXT: CPW B5, B6{{$}}
; DIS-NEXT: CPW A14, SP{{$}}
; DIS-NEXT: CPW B15, B14{{$}}

; MC: CPW A1, A0{{.*}}<MCInst #{{[0-9]+}} CPWrr
; MC-NEXT: <MCOperand Reg:A0>
; MC-NEXT: <MCOperand Reg:A1>>

        cpw A1,A0
        CPW B5,B6
        CPW A14,SP
        CPW SP,B14
