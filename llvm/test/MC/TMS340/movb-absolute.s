; RUN: llvm-mc -triple=tms340 -mcpu=tms34010 -show-encoding %s | FileCheck %s --check-prefix=ENC
; RUN: echo e1 05 00 00 00 00 e2 07 00 00 00 00 22 9c 22 ae 00 00 \
; RUN:      22 bc 00 00 00 00 fd 05 ff ff ff ff fc 07 ff ff ff ff ef 05 01 00 00 80 \
; RUN:      ff 07 98 ba dc fe e3 07 78 56 34 12 f0 05 01 00 01 00 \
; RUN:   | llvm-mc -triple=tms340 -mcpu=tms34010 -disassemble --hex > %t
; RUN: FileCheck %s --check-prefix=DIS < %t
; RUN: llvm-mc -triple=tms340 -mcpu=tms34010 -show-encoding < %t | FileCheck %s --check-prefix=ENC

; RUN: llvm-mc -triple=tms340 -mcpu=tms34020 -show-encoding %s | FileCheck %s --check-prefix=ENC
; RUN: echo e1 05 00 00 00 00 e2 07 00 00 00 00 22 9c 22 ae 00 00 \
; RUN:      22 bc 00 00 00 00 fd 05 ff ff ff ff fc 07 ff ff ff ff ef 05 01 00 00 80 \
; RUN:      ff 07 98 ba dc fe e3 07 78 56 34 12 f0 05 01 00 01 00 \
; RUN:   | llvm-mc -triple=tms340 -mcpu=tms34020 -disassemble --hex > %t
; RUN: FileCheck %s --check-prefix=DIS < %t
; RUN: llvm-mc -triple=tms340 -mcpu=tms34020 -show-encoding < %t | FileCheck %s --check-prefix=ENC

; RUN: llvm-mc -triple=tms340 -show-inst %s | FileCheck %s --check-prefix=MC
; RUN: echo fd 05 ff ff ff ff fc 07 ff ff ff ff \
; RUN:   | llvm-mc -triple=tms340 -disassemble --hex -show-inst | FileCheck %s --check-prefix=MC

; MC:      MOVB B13, @4294967295{{.*}}<MCInst #{{[0-9]+}} MOVBra
; MC-NEXT: <MCOperand Imm:4294967295>
; MC-NEXT: <MCOperand Reg:B13>>
; MC:      MOVB @4294967295, B12{{.*}}<MCInst #{{[0-9]+}} MOVBar
; MC-NEXT: <MCOperand Reg:B12>
; MC-NEXT: <MCOperand Imm:4294967295>>

; TI encodes the register in the low five bits of the first word.
; The low and high address words follow in that order.

; ENC:      MOVB A1, @0{{.*}}encoding: [0xe1,0x05,0x00,0x00,0x00,0x00]
; ENC-NEXT: MOVB @0, A2{{.*}}encoding: [0xe2,0x07,0x00,0x00,0x00,0x00]
; ENC-NEXT: MOVB *A1, *A2{{.*}}encoding: [0x22,0x9c]
; ENC-NEXT: MOVB *A1(0), A2{{.*}}encoding: [0x22,0xae,0x00,0x00]
; ENC-NEXT: MOVB *A1(0), *A2(0){{.*}}encoding: [0x22,0xbc,0x00,0x00,0x00,0x00]
; ENC-NEXT: MOVB B13, @4294967295{{.*}}encoding: [0xfd,0x05,0xff,0xff,0xff,0xff]
; ENC-NEXT: MOVB @4294967295, B12{{.*}}encoding: [0xfc,0x07,0xff,0xff,0xff,0xff]
; ENC-NEXT: MOVB SP, @2147483649{{.*}}encoding: [0xef,0x05,0x01,0x00,0x00,0x80]
; ENC-NEXT: MOVB @4275878552, B15{{.*}}encoding: [0xff,0x07,0x98,0xba,0xdc,0xfe]
; ENC-NEXT: MOVB @305419896, A3{{.*}}encoding: [0xe3,0x07,0x78,0x56,0x34,0x12]
; ENC-NEXT: MOVB B0, @65537{{.*}}encoding: [0xf0,0x05,0x01,0x00,0x01,0x00]

; DIS:      MOVB A1, @0{{$}}
; DIS-NEXT: MOVB @0, A2{{$}}
; DIS-NEXT: MOVB *A1, *A2{{$}}
; DIS-NEXT: MOVB *A1(0), A2{{$}}
; DIS-NEXT: MOVB *A1(0), *A2(0){{$}}
; DIS-NEXT: MOVB B13, @4294967295{{$}}
; DIS-NEXT: MOVB @4294967295, B12{{$}}
; DIS-NEXT: MOVB SP, @2147483649{{$}}
; DIS-NEXT: MOVB @4275878552, B15{{$}}
; DIS-NEXT: MOVB @305419896, A3{{$}}
; DIS-NEXT: MOVB B0, @65537{{$}}

        MOVB A1, @ 0
        MOVB @0, A2
        MOVB *A1, *A2
        MOVB *A1(0), A2
        MOVB *A1(0), *A2(0)
        movb b13, @0FFFFFFFFh
        MOVB @4294967295, B12
        MOVB A15, @0x80000001
        MOVB @0FEDCBA98h, B15
        MOVB @(0x12340000 + 0x5678), A3
        MOVB B0, @10001h
