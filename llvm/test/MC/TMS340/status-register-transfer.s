; RUN: llvm-mc -triple=tms340 -mcpu=tms34010 -show-encoding %s | FileCheck %s --check-prefix=ENC
; RUN: echo 80 01 9c 01 8f 01 a1 01 bf 01 c0 01 | llvm-mc -triple=tms340 -mcpu=tms34010 -disassemble --hex > %t
; RUN: FileCheck %s --check-prefix=DIS < %t
; RUN: llvm-mc -triple=tms340 -mcpu=tms34010 -show-encoding < %t | FileCheck %s --check-prefix=ENC
; RUN: llvm-mc -triple=tms340 -mcpu=tms34010 -show-inst %s | FileCheck %s --check-prefix=MC
; RUN: echo 80 01 9c 01 8f 01 a1 01 bf 01 c0 01 | llvm-mc -triple=tms340 -mcpu=tms34010 -disassemble --hex -show-inst | FileCheck %s --check-prefix=MC

; RUN: llvm-mc -triple=tms340 -mcpu=tms34020 -show-encoding %s | FileCheck %s --check-prefix=ENC
; RUN: echo 80 01 9c 01 8f 01 a1 01 bf 01 c0 01 | llvm-mc -triple=tms340 -mcpu=tms34020 -disassemble --hex > %t
; RUN: FileCheck %s --check-prefix=DIS < %t
; RUN: llvm-mc -triple=tms340 -mcpu=tms34020 -show-encoding < %t | FileCheck %s --check-prefix=ENC
; RUN: llvm-mc -triple=tms340 -mcpu=tms34020 -show-inst %s | FileCheck %s --check-prefix=MC
; RUN: echo 80 01 9c 01 8f 01 a1 01 bf 01 c0 01 | llvm-mc -triple=tms340 -mcpu=tms34020 -disassemble --hex -show-inst | FileCheck %s --check-prefix=MC

; TI GETST and PUTST encode the general register in bits 4-0.

; ENC:      GETST A0{{.*}}encoding: [0x80,0x01]
; ENC-NEXT: GETST B12{{.*}}encoding: [0x9c,0x01]
; ENC-NEXT: GETST SP{{.*}}encoding: [0x8f,0x01]
; ENC-NEXT: PUTST A1{{.*}}encoding: [0xa1,0x01]
; ENC-NEXT: PUTST B15{{.*}}encoding: [0xbf,0x01]
; ENC-NEXT: POPST{{.*}}encoding: [0xc0,0x01]

; DIS:      GETST A0{{$}}
; DIS-NEXT: GETST B12{{$}}
; DIS-NEXT: GETST SP{{$}}
; DIS-NEXT: PUTST A1{{$}}
; DIS-NEXT: PUTST B15{{$}}
; DIS-NEXT: POPST{{$}}

; MC: GETST B12{{.*}}<MCInst #{{[0-9]+}} GETST
; MC-NEXT: <MCOperand Reg:B12>>
; MC: PUTST B15{{.*}}<MCInst #{{[0-9]+}} PUTST
; MC-NEXT: <MCOperand Reg:B15>>

        GETST A0
        getst b12
        GETST A15
        PUTST A1
        PUTST B15
        POPST
