; RUN: llvm-mc -triple=tms340 -mcpu=tms34010 -show-encoding %s | FileCheck %s --check-prefix=ENC
; RUN: echo 40 01 5c 01 2f 01 3f 01 21 00 3e 00 60 01 | llvm-mc -triple=tms340 -mcpu=tms34010 -disassemble --hex > %t
; RUN: FileCheck %s --check-prefix=DIS < %t
; RUN: llvm-mc -triple=tms340 -mcpu=tms34010 -show-encoding < %t | FileCheck %s --check-prefix=ENC
; RUN: llvm-mc -triple=tms340 -mcpu=tms34010 -show-inst %s | FileCheck %s --check-prefix=MC
; RUN: echo 40 01 5c 01 2f 01 3f 01 21 00 3e 00 60 01 | llvm-mc -triple=tms340 -mcpu=tms34010 -disassemble --hex -show-inst | FileCheck %s --check-prefix=MC

; RUN: llvm-mc -triple=tms340 -mcpu=tms34020 -show-encoding %s | FileCheck %s --check-prefix=ENC
; RUN: echo 40 01 5c 01 2f 01 3f 01 21 00 3e 00 60 01 | llvm-mc -triple=tms340 -mcpu=tms34020 -disassemble --hex > %t
; RUN: FileCheck %s --check-prefix=DIS < %t
; RUN: llvm-mc -triple=tms340 -mcpu=tms34020 -show-encoding < %t | FileCheck %s --check-prefix=ENC
; RUN: llvm-mc -triple=tms340 -mcpu=tms34020 -show-inst %s | FileCheck %s --check-prefix=MC
; RUN: echo 40 01 5c 01 2f 01 3f 01 21 00 3e 00 60 01 | llvm-mc -triple=tms340 -mcpu=tms34020 -disassemble --hex -show-inst | FileCheck %s --check-prefix=MC

; TI GETPC, EXGPC and REV encode the general register in bits 4-0.

; ENC:      GETPC A0{{.*}}encoding: [0x40,0x01]
; ENC-NEXT: GETPC B12{{.*}}encoding: [0x5c,0x01]
; ENC-NEXT: EXGPC SP{{.*}}encoding: [0x2f,0x01]
; ENC-NEXT: EXGPC B15{{.*}}encoding: [0x3f,0x01]
; ENC-NEXT: REV A1{{.*}}encoding: [0x21,0x00]
; ENC-NEXT: REV B14{{.*}}encoding: [0x3e,0x00]
; ENC-NEXT: JUMP A0{{.*}}encoding: [0x60,0x01]

; DIS:      GETPC A0{{$}}
; DIS-NEXT: GETPC B12{{$}}
; DIS-NEXT: EXGPC SP{{$}}
; DIS-NEXT: EXGPC B15{{$}}
; DIS-NEXT: REV A1{{$}}
; DIS-NEXT: REV B14{{$}}
; DIS-NEXT: JUMP A0{{$}}

; MC: GETPC B12{{.*}}<MCInst #{{[0-9]+}} GETPC
; MC-NEXT: <MCOperand Reg:B12>>
; MC: EXGPC B15{{.*}}<MCInst #{{[0-9]+}} EXGPC
; MC-NEXT: <MCOperand Reg:B15>
; MC-NEXT: <MCOperand Reg:B15>>
; MC: REV B14{{.*}}<MCInst #{{[0-9]+}} REV
; MC-NEXT: <MCOperand Reg:B14>>

        GETPC A0
        getpc b12
        EXGPC A15
        EXGPC B15
        REV A1
        REV B14
        JUMP A0
