; RUN: llvm-mc -triple=tms340 -mcpu=tms34010 -show-encoding -verify %s | FileCheck %s --check-prefix=ENC
; RUN: echo 20 4a bc 4b f4 4b 7f 4a e0 1f d3 1f 0f 1c 08 1e fe 1d f1 1f 1f 1c \
; RUN:   | llvm-mc -triple=tms340 -mcpu=tms34010 -disassemble --hex > %t
; RUN: FileCheck %s --check-prefix=DIS < %t
; RUN: llvm-mc -triple=tms340 -mcpu=tms34010 -show-encoding < %t | FileCheck %s --check-prefix=ENC

; RUN: llvm-mc -triple=tms340 -mcpu=tms34020 -show-encoding -verify %s | FileCheck %s --check-prefix=ENC
; RUN: echo 20 4a bc 4b f4 4b 7f 4a e0 1f d3 1f 0f 1c 08 1e fe 1d f1 1f 1f 1c \
; RUN:   | llvm-mc -triple=tms340 -mcpu=tms34020 -disassemble --hex > %t
; RUN: FileCheck %s --check-prefix=DIS < %t
; RUN: llvm-mc -triple=tms340 -mcpu=tms34020 -show-encoding < %t | FileCheck %s --check-prefix=ENC

; RUN: llvm-mc -triple=tms340 -show-inst -verify %s | FileCheck %s --check-prefix=MC
; RUN: echo 20 4a e0 1f | llvm-mc -triple=tms340 -disassemble --hex \
; RUN:   -show-inst | FileCheck %s --check-prefix=MC

; MC:      BTST A1, A0{{.*}}<MCInst #{{[0-9]+}} BTSTrr
; MC-NEXT: <MCOperand Reg:A0>
; MC-NEXT: <MCOperand Reg:A1>>
; MC:      BTST 0, A0{{.*}}<MCInst #{{[0-9]+}} BTSTri
; MC-NEXT: <MCOperand Reg:A0>
; MC-NEXT: <MCOperand Imm:0>>

; TI's opcode diagrams place the one's complement of the bit index
; in bits 9-5, or the source register number in bits 8-5.

; ENC:      BTST A1, A0{{.*}}encoding: [0x20,0x4a]
; ENC-NEXT: BTST B13, B12{{.*}}encoding: [0xbc,0x4b]
; ENC-NEXT: BTST B15, B4{{.*}}encoding: [0xf4,0x4b]
; ENC-NEXT: BTST B3, B15{{.*}}encoding: [0x7f,0x4a]
; ENC-NEXT: BTST 0, A0{{.*}}encoding: [0xe0,0x1f]
; ENC-NEXT: BTST 1, B3{{.*}}encoding: [0xd3,0x1f]
; ENC-NEXT: BTST 31, SP{{.*}}encoding: [0x0f,0x1c]
; ENC-NEXT: BTST 15, A8{{.*}}encoding: [0x08,0x1e]
; ENC-NEXT: BTST 16, B14{{.*}}encoding: [0xfe,0x1d]
; ENC-NEXT: BTST 0, B1{{.*}}encoding: [0xf1,0x1f]
; ENC-NEXT: BTST 31, B15{{.*}}encoding: [0x1f,0x1c]

; DIS:      BTST A1, A0{{$}}
; DIS-NEXT: BTST B13, B12{{$}}
; DIS-NEXT: BTST B15, B4{{$}}
; DIS-NEXT: BTST B3, B15{{$}}
; DIS-NEXT: BTST 0, A0{{$}}
; DIS-NEXT: BTST 1, B3{{$}}
; DIS-NEXT: BTST 31, SP{{$}}
; DIS-NEXT: BTST 15, A8{{$}}
; DIS-NEXT: BTST 16, B14{{$}}
; DIS-NEXT: BTST 0, B1{{$}}
; DIS-NEXT: BTST 31, B15{{$}}

        BTST A1, A0
        btst b13, b12
        BTST SP, B4
        BTST B3, SP
        BTST 0, A0
        BTST 1, B3
        BTST 01Fh, A15
        BTST (7 + 8), A8
        BTST 16, B14
; expected-warning@+1 {{bit index truncated to 5 bits}}
        BTST 32, B1
; expected-warning@+1 {{bit index truncated to 5 bits}}
        BTST 63, B15
