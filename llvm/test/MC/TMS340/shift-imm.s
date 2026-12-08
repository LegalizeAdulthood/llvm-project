; RUN: llvm-mc -triple=tms340 -mcpu=tms34010 -show-encoding -verify %s | FileCheck %s --check-prefix=ENC
; RUN: echo 00 20 31 20 ef 23 1f 24 84 24 f4 27 f4 63 0f 28 f9 2b 03 2b \
; RUN:      22 28 bc 65 12 2c e1 2f 17 2f 3f 2c 05 20 26 24 f4 2b 22 2c \
; RUN:   | llvm-mc -triple=tms340 -mcpu=tms34010 -disassemble --hex > %t
; RUN: FileCheck %s --check-prefix=DIS < %t
; RUN: llvm-mc -triple=tms340 -mcpu=tms34010 -show-encoding < %t | FileCheck %s --check-prefix=ENC

; RUN: llvm-mc -triple=tms340 -mcpu=tms34020 -show-encoding -verify %s | FileCheck %s --check-prefix=ENC
; RUN: echo 00 20 31 20 ef 23 1f 24 84 24 f4 27 f4 63 0f 28 f9 2b 03 2b \
; RUN:      22 28 bc 65 12 2c e1 2f 17 2f 3f 2c 05 20 26 24 f4 2b 22 2c \
; RUN:   | llvm-mc -triple=tms340 -mcpu=tms34020 -disassemble --hex > %t
; RUN: FileCheck %s --check-prefix=DIS < %t
; RUN: llvm-mc -triple=tms340 -mcpu=tms34020 -show-encoding < %t | FileCheck %s --check-prefix=ENC

; RUN: llvm-mc -triple=tms340 -show-inst -verify %s | FileCheck %s --check-prefix=MC
; RUN: echo 31 20 f9 2b | llvm-mc -triple=tms340 -disassemble --hex \
; RUN:   -show-inst | FileCheck %s --check-prefix=MC

; MC:      SLA 1, B1{{.*}}<MCInst #{{[0-9]+}} SLAri
; MC-NEXT: <MCOperand Reg:B1>
; MC-NEXT: <MCOperand Reg:B1>
; MC-NEXT: <MCOperand Imm:1>>
; MC:      SRA 1, B9{{.*}}<MCInst #{{[0-9]+}} SRAri
; MC-NEXT: <MCOperand Reg:B9>
; MC-NEXT: <MCOperand Reg:B9>
; MC-NEXT: <MCOperand Imm:1>>

; TI's opcode diagrams put the count field in bits 9-5. Left shifts
; store the count. Right shifts store its five-bit two's complement.

; ENC:      SLA 0, A0{{.*}}encoding: [0x00,0x20]
; ENC-NEXT: SLA 1, B1{{.*}}encoding: [0x31,0x20]
; ENC-NEXT: SLA 31, SP{{.*}}encoding: [0xef,0x23]
; ENC-NEXT: SLL 0, B15{{.*}}encoding: [0x1f,0x24]
; ENC-NEXT: SLL 4, A4{{.*}}encoding: [0x84,0x24]
; ENC-NEXT: SLL 31, B4{{.*}}encoding: [0xf4,0x27]
; ENC-NEXT: SLL B15, B4{{.*}}encoding: [0xf4,0x63]
; ENC-NEXT: SRA 0, SP{{.*}}encoding: [0x0f,0x28]
; ENC-NEXT: SRA 1, B9{{.*}}encoding: [0xf9,0x2b]
; ENC-NEXT: SRA 8, A3{{.*}}encoding: [0x03,0x2b]
; ENC-NEXT: SRA 31, A2{{.*}}encoding: [0x22,0x28]
; ENC-NEXT: SRA B13, B12{{.*}}encoding: [0xbc,0x65]
; ENC-NEXT: SRL 0, B2{{.*}}encoding: [0x12,0x2c]
; ENC-NEXT: SRL 1, A1{{.*}}encoding: [0xe1,0x2f]
; ENC-NEXT: SRL 8, B7{{.*}}encoding: [0x17,0x2f]
; ENC-NEXT: SRL 31, B15{{.*}}encoding: [0x3f,0x2c]
; ENC-NEXT: SLA 0, A5{{.*}}encoding: [0x05,0x20]
; ENC-NEXT: SLL 1, A6{{.*}}encoding: [0x26,0x24]
; ENC-NEXT: SRA 1, B4{{.*}}encoding: [0xf4,0x2b]
; ENC-NEXT: SRL 31, A2{{.*}}encoding: [0x22,0x2c]

; DIS:      SLA 0, A0{{$}}
; DIS-NEXT: SLA 1, B1{{$}}
; DIS-NEXT: SLA 31, SP{{$}}
; DIS-NEXT: SLL 0, B15{{$}}
; DIS-NEXT: SLL 4, A4{{$}}
; DIS-NEXT: SLL 31, B4{{$}}
; DIS-NEXT: SLL B15, B4{{$}}
; DIS-NEXT: SRA 0, SP{{$}}
; DIS-NEXT: SRA 1, B9{{$}}
; DIS-NEXT: SRA 8, A3{{$}}
; DIS-NEXT: SRA 31, A2{{$}}
; DIS-NEXT: SRA B13, B12{{$}}
; DIS-NEXT: SRL 0, B2{{$}}
; DIS-NEXT: SRL 1, A1{{$}}
; DIS-NEXT: SRL 8, B7{{$}}
; DIS-NEXT: SRL 31, B15{{$}}
; DIS-NEXT: SLA 0, A5{{$}}
; DIS-NEXT: SLL 1, A6{{$}}
; DIS-NEXT: SRA 1, B4{{$}}
; DIS-NEXT: SRL 31, A2{{$}}

        .set COUNT, 8
        SLA 0, A0
        SLA 1, B1
        SLA 31, A15
        SLL 0, B15
        sll (2 + 2), a4
        SLL 31, B4
        SLL SP, B4
        SRA 0, SP
        SRA 1, B9
        SRA COUNT, A3
        SRA 31, A2
        SRA B13, B12
        SRL 0, B2
        SRL 1, A1
        SRL 8, B7
        SRL 01Fh, B15
; expected-warning@+1 {{shift count truncated to 5 bits}}
        SLA 32, A5
; expected-warning@+1 {{shift count truncated to 5 bits}}
        SLL 33, A6
; expected-warning@+1 {{shift count truncated to 5 bits}}
        SRA 33, B4
; expected-warning@+1 {{shift count truncated to 5 bits}}
        SRL 63, A2
