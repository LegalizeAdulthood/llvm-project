; RUN: llvm-mc -triple=tms340 -mcpu=tms34010 -show-encoding %s | FileCheck %s --check-prefix=ENC
; RUN: echo 22 50 f3 51 d3 52 61 52 85 54 1f 54 bc 57 43 56 ef 03 f7 03 de 57 ef 57 ff 57 \
; RUN:   | llvm-mc -triple=tms340 -mcpu=tms34010 -disassemble --hex > %t
; RUN: FileCheck %s --check-prefix=DIS < %t
; RUN: llvm-mc -triple=tms340 -mcpu=tms34010 -show-encoding < %t | FileCheck %s --check-prefix=ENC

; RUN: llvm-mc -triple=tms340 -mcpu=tms34020 -show-encoding %s | FileCheck %s --check-prefix=ENC
; RUN: echo 22 50 f3 51 d3 52 61 52 85 54 1f 54 bc 57 43 56 ef 03 f7 03 de 57 ef 57 ff 57 \
; RUN:   | llvm-mc -triple=tms340 -mcpu=tms34020 -disassemble --hex > %t
; RUN: FileCheck %s --check-prefix=DIS < %t
; RUN: llvm-mc -triple=tms340 -mcpu=tms34020 -show-encoding < %t | FileCheck %s --check-prefix=ENC

; RUN: llvm-mc -triple=tms340 -show-inst %s | FileCheck %s --check-prefix=MC
; RUN: echo 22 50 f7 03 de 57 | llvm-mc -triple=tms340 -disassemble --hex \
; RUN:   -show-inst | FileCheck %s --check-prefix=MC

; MC:      AND A1, A2{{.*}}<MCInst #{{[0-9]+}} ANDrr
; MC-NEXT: <MCOperand Reg:A2>
; MC-NEXT: <MCOperand Reg:A2>
; MC-NEXT: <MCOperand Reg:A1>>
; MC:      NOT B7{{.*}}<MCInst #{{[0-9]+}} NOT
; MC-NEXT: <MCOperand Reg:B7>
; MC-NEXT: <MCOperand Reg:B7>>
; MC:      XOR B14, B14{{.*}}<MCInst #{{[0-9]+}} XORrr
; MC-NEXT: <MCOperand Reg:B14>
; MC-NEXT: <MCOperand Reg:B14>
; MC-NEXT: <MCOperand Reg:B14>>

; TI's opcode diagrams place SSSS R DDDD below the seven-bit opcode
; for the two-register forms, and R DDDD below the 11-bit NOT opcode.
; CLR uses the XOR opcode with the same register in both fields.

; ENC:      AND A1, A2{{.*}}encoding: [0x22,0x50]
; ENC-NEXT: AND B15, B3{{.*}}encoding: [0xf3,0x51]
; ENC-NEXT: ANDN B6, B3{{.*}}encoding: [0xd3,0x52]
; ENC-NEXT: ANDN A3, A1{{.*}}encoding: [0x61,0x52]
; ENC-NEXT: OR A4, A5{{.*}}encoding: [0x85,0x54]
; ENC-NEXT: OR B0, B15{{.*}}encoding: [0x1f,0x54]
; ENC-NEXT: XOR B13, B12{{.*}}encoding: [0xbc,0x57]
; ENC-NEXT: XOR A2, A3{{.*}}encoding: [0x43,0x56]
; ENC-NEXT: NOT SP{{.*}}encoding: [0xef,0x03]
; ENC-NEXT: NOT B7{{.*}}encoding: [0xf7,0x03]
; ENC-NEXT: XOR B14, B14{{.*}}encoding: [0xde,0x57]
; ENC-NEXT: XOR SP, SP{{.*}}encoding: [0xef,0x57]
; ENC-NEXT: XOR B15, B15{{.*}}encoding: [0xff,0x57]

; DIS:      AND A1, A2{{$}}
; DIS-NEXT: AND B15, B3{{$}}
; DIS-NEXT: ANDN B6, B3{{$}}
; DIS-NEXT: ANDN A3, A1{{$}}
; DIS-NEXT: OR A4, A5{{$}}
; DIS-NEXT: OR B0, B15{{$}}
; DIS-NEXT: XOR B13, B12{{$}}
; DIS-NEXT: XOR A2, A3{{$}}
; DIS-NEXT: NOT SP{{$}}
; DIS-NEXT: NOT B7{{$}}
; DIS-NEXT: XOR B14, B14{{$}}
; DIS-NEXT: XOR SP, SP{{$}}
; DIS-NEXT: XOR B15, B15{{$}}

        AND A1, A2
        AND SP, B3
        ANDN B6, B3
        andn a3, a1
        OR A4, A5
        OR B0, SP
        XOR B13, B12
        XOR A2, A3
        NOT A15
        NOT B7
        CLR B14
        CLR SP
        CLR B15
