; RUN: llvm-mc -triple=tms340 -mcpu=tms34010 -show-encoding -verify %s | FileCheck %s --check-prefix=ENC
; RUN: echo 22 68 bc 69 f4 69 7f 68 02 30 33 30 ef 33 08 32 11 30 ff 33 \
; RUN:   | llvm-mc -triple=tms340 -mcpu=tms34010 -disassemble --hex > %t
; RUN: FileCheck %s --check-prefix=DIS < %t
; RUN: llvm-mc -triple=tms340 -mcpu=tms34010 -show-encoding < %t | FileCheck %s --check-prefix=ENC

; RUN: llvm-mc -triple=tms340 -mcpu=tms34020 -show-encoding -verify %s | FileCheck %s --check-prefix=ENC
; RUN: echo 22 68 bc 69 f4 69 7f 68 02 30 33 30 ef 33 08 32 11 30 ff 33 \
; RUN:   | llvm-mc -triple=tms340 -mcpu=tms34020 -disassemble --hex > %t
; RUN: FileCheck %s --check-prefix=DIS < %t
; RUN: llvm-mc -triple=tms340 -mcpu=tms34020 -show-encoding < %t | FileCheck %s --check-prefix=ENC

; RUN: llvm-mc -triple=tms340 -show-inst -verify %s | FileCheck %s --check-prefix=MC
; RUN: echo 22 68 02 30 | llvm-mc -triple=tms340 -disassemble --hex \
; RUN:   -show-inst | FileCheck %s --check-prefix=MC

; MC:      RL A1, A2{{.*}}<MCInst #{{[0-9]+}} RLrr
; MC-NEXT: <MCOperand Reg:A2>
; MC-NEXT: <MCOperand Reg:A2>
; MC-NEXT: <MCOperand Reg:A1>>
; MC:      RL 0, A2{{.*}}<MCInst #{{[0-9]+}} RLri
; MC-NEXT: <MCOperand Reg:A2>
; MC-NEXT: <MCOperand Reg:A2>
; MC-NEXT: <MCOperand Imm:0>>

; TI's opcode diagrams put the rotate count in bits 9-5 for RL K, Rd
; and the count register number in bits 8-5 for RL Rs, Rd.

; ENC:      RL A1, A2{{.*}}encoding: [0x22,0x68]
; ENC-NEXT: RL B13, B12{{.*}}encoding: [0xbc,0x69]
; ENC-NEXT: RL B15, B4{{.*}}encoding: [0xf4,0x69]
; ENC-NEXT: RL B3, B15{{.*}}encoding: [0x7f,0x68]
; ENC-NEXT: RL 0, A2{{.*}}encoding: [0x02,0x30]
; ENC-NEXT: RL 1, B3{{.*}}encoding: [0x33,0x30]
; ENC-NEXT: RL 31, SP{{.*}}encoding: [0xef,0x33]
; ENC-NEXT: RL 16, A8{{.*}}encoding: [0x08,0x32]
; ENC-NEXT: RL 0, B1{{.*}}encoding: [0x11,0x30]
; ENC-NEXT: RL 31, B15{{.*}}encoding: [0xff,0x33]

; DIS:      RL A1, A2{{$}}
; DIS-NEXT: RL B13, B12{{$}}
; DIS-NEXT: RL B15, B4{{$}}
; DIS-NEXT: RL B3, B15{{$}}
; DIS-NEXT: RL 0, A2{{$}}
; DIS-NEXT: RL 1, B3{{$}}
; DIS-NEXT: RL 31, SP{{$}}
; DIS-NEXT: RL 16, A8{{$}}
; DIS-NEXT: RL 0, B1{{$}}
; DIS-NEXT: RL 31, B15{{$}}

        RL A1, A2
        rl b13, b12
        RL SP, B4
        RL B3, SP
        RL 0, A2
        RL 1, B3
        RL 01Fh, A15
        RL (8 + 8), A8
; expected-warning@+1 {{shift count truncated to 5 bits}}
        RL 32, B1
; expected-warning@+1 {{shift count truncated to 5 bits}}
        RL 63, B15
