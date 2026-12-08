; RUN: llvm-mc -triple=tms340 -mcpu=tms34010 -show-encoding %s | FileCheck %s --check-prefix=ENC
; RUN: echo 22 60 bc 61 f4 61 85 62 71 62 9f 62 c7 64 19 65 2f 64 e0 67 5c 66 ff 67 \
; RUN:   | llvm-mc -triple=tms340 -mcpu=tms34010 -disassemble --hex > %t
; RUN: FileCheck %s --check-prefix=DIS < %t
; RUN: llvm-mc -triple=tms340 -mcpu=tms34010 -show-encoding < %t | FileCheck %s --check-prefix=ENC

; RUN: llvm-mc -triple=tms340 -mcpu=tms34020 -show-encoding %s | FileCheck %s --check-prefix=ENC
; RUN: echo 22 60 bc 61 f4 61 85 62 71 62 9f 62 c7 64 19 65 2f 64 e0 67 5c 66 ff 67 \
; RUN:   | llvm-mc -triple=tms340 -mcpu=tms34020 -disassemble --hex > %t
; RUN: FileCheck %s --check-prefix=DIS < %t
; RUN: llvm-mc -triple=tms340 -mcpu=tms34020 -show-encoding < %t | FileCheck %s --check-prefix=ENC

; RUN: llvm-mc -triple=tms340 -show-inst %s | FileCheck %s --check-prefix=MC
; RUN: echo 22 60 5c 66 | llvm-mc -triple=tms340 -disassemble --hex \
; RUN:   -show-inst | FileCheck %s --check-prefix=MC

; MC:      SLA A1, A2{{.*}}<MCInst #{{[0-9]+}} SLArr
; MC-NEXT: <MCOperand Reg:A2>
; MC-NEXT: <MCOperand Reg:A2>
; MC-NEXT: <MCOperand Reg:A1>>
; MC:      SRL B2, B12{{.*}}<MCInst #{{[0-9]+}} SRLrr
; MC-NEXT: <MCOperand Reg:B12>
; MC-NEXT: <MCOperand Reg:B12>
; MC-NEXT: <MCOperand Reg:B2>>

; Both TI guides encode the count register in bits 8-5, the shared
; register file in bit 4, and the destination register in bits 3-0.

; ENC:      SLA A1, A2{{.*}}encoding: [0x22,0x60]
; ENC-NEXT: SLA B13, B12{{.*}}encoding: [0xbc,0x61]
; ENC-NEXT: SLA B15, B4{{.*}}encoding: [0xf4,0x61]
; ENC-NEXT: SLL A4, A5{{.*}}encoding: [0x85,0x62]
; ENC-NEXT: SLL B3, B1{{.*}}encoding: [0x71,0x62]
; ENC-NEXT: SLL B4, B15{{.*}}encoding: [0x9f,0x62]
; ENC-NEXT: SRA A6, A7{{.*}}encoding: [0xc7,0x64]
; ENC-NEXT: SRA B8, B9{{.*}}encoding: [0x19,0x65]
; ENC-NEXT: SRA A1, SP{{.*}}encoding: [0x2f,0x64]
; ENC-NEXT: SRL SP, A0{{.*}}encoding: [0xe0,0x67]
; ENC-NEXT: SRL B2, B12{{.*}}encoding: [0x5c,0x66]
; ENC-NEXT: SRL B15, B15{{.*}}encoding: [0xff,0x67]

; DIS:      SLA A1, A2{{$}}
; DIS-NEXT: SLA B13, B12{{$}}
; DIS-NEXT: SLA B15, B4{{$}}
; DIS-NEXT: SLL A4, A5{{$}}
; DIS-NEXT: SLL B3, B1{{$}}
; DIS-NEXT: SLL B4, B15{{$}}
; DIS-NEXT: SRA A6, A7{{$}}
; DIS-NEXT: SRA B8, B9{{$}}
; DIS-NEXT: SRA A1, SP{{$}}
; DIS-NEXT: SRL SP, A0{{$}}
; DIS-NEXT: SRL B2, B12{{$}}
; DIS-NEXT: SRL B15, B15{{$}}

        SLA A1, A2
        SLA B13, B12
        SLA SP, B4
        sll a4, a5
        SLL B3, B1
        SLL B4, SP
        SRA A6, A7
        SRA B8, B9
        SRA A1, A15
        SRL A15, A0
        SRL B2, B12
        SRL B15, B15
