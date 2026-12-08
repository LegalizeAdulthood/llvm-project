; RUN: llvm-mc -triple=tms340 -mcpu=tms34010 -show-encoding %s | FileCheck %s --check-prefix=ENC
; RUN: echo c0 05 78 56 34 12 ef cd ab 90 c0 07 ff ff ff ff 00 00 00 00 01 d4 00 00 00 00 1c d6 78 56 34 12 40 03 00 00 00 00 01 00 00 00 | llvm-mc -triple=tms340 -mcpu=tms34010 -disassemble --hex > %t
; RUN: FileCheck %s --check-prefix=DIS < %t
; RUN: llvm-mc -triple=tms340 -mcpu=tms34010 -show-encoding < %t | FileCheck %s --check-prefix=ENC
; RUN: llvm-mc -triple=tms340 -mcpu=tms34010 -show-inst %s | FileCheck %s --check-prefix=MC
; RUN: echo c0 05 78 56 34 12 ef cd ab 90 c0 07 ff ff ff ff 00 00 00 00 01 d4 00 00 00 00 1c d6 78 56 34 12 40 03 00 00 00 00 01 00 00 00 | llvm-mc -triple=tms340 -mcpu=tms34010 -disassemble --hex -show-inst | FileCheck %s --check-prefix=MC

; RUN: llvm-mc -triple=tms340 -mcpu=tms34020 -show-encoding %s | FileCheck %s --check-prefix=ENC
; RUN: echo c0 05 78 56 34 12 ef cd ab 90 c0 07 ff ff ff ff 00 00 00 00 01 d4 00 00 00 00 1c d6 78 56 34 12 40 03 00 00 00 00 01 00 00 00 | llvm-mc -triple=tms340 -mcpu=tms34020 -disassemble --hex > %t
; RUN: FileCheck %s --check-prefix=DIS < %t
; RUN: llvm-mc -triple=tms340 -mcpu=tms34020 -show-encoding < %t | FileCheck %s --check-prefix=ENC
; RUN: llvm-mc -triple=tms340 -mcpu=tms34020 -show-inst %s | FileCheck %s --check-prefix=MC
; RUN: echo c0 05 78 56 34 12 ef cd ab 90 c0 07 ff ff ff ff 00 00 00 00 01 d4 00 00 00 00 1c d6 78 56 34 12 40 03 00 00 00 00 01 00 00 00 | llvm-mc -triple=tms340 -mcpu=tms34020 -disassemble --hex -show-inst | FileCheck %s --check-prefix=MC

; TI TMS34010 User's Guide, pp. 12-155 and 12-157, and
; TMS34020 User's Guide, p. 13-163.

; ENC:      MOVE @305419896, @2427178479, 0{{.*}}encoding: [0xc0,0x05,0x78,0x56,0x34,0x12,0xef,0xcd,0xab,0x90]
; ENC-NEXT: MOVE @4294967295, @0, 1{{.*}}encoding: [0xc0,0x07,0xff,0xff,0xff,0xff,0x00,0x00,0x00,0x00]
; ENC-NEXT: MOVE @0, *A1+, 0{{.*}}encoding: [0x01,0xd4,0x00,0x00,0x00,0x00]
; ENC-NEXT: MOVE @305419896, *B12+, 1{{.*}}encoding: [0x1c,0xd6,0x78,0x56,0x34,0x12]
; ENC-NEXT: MOVB @0, @1{{.*}}encoding: [0x40,0x03,0x00,0x00,0x00,0x00,0x01,0x00,0x00,0x00]

; DIS:      MOVE @305419896, @2427178479, 0{{$}}
; DIS-NEXT: MOVE @4294967295, @0, 1{{$}}
; DIS-NEXT: MOVE @0, *A1+, 0{{$}}
; DIS-NEXT: MOVE @305419896, *B12+, 1{{$}}
; DIS-NEXT: MOVB @0, @1{{$}}

; MC:      MOVE @305419896, @2427178479, 0{{.*}}<MCInst #{{[0-9]+}} MOVEaa
; MC-NEXT: <MCOperand Imm:2427178479>
; MC-NEXT: <MCOperand Imm:305419896>
; MC-NEXT: <MCOperand Imm:0>>
; MC:      MOVE @305419896, *B12+, 1{{.*}}<MCInst #{{[0-9]+}} MOVEamp
; MC-NEXT: <MCOperand Reg:B12>
; MC-NEXT: <MCOperand Reg:B12>
; MC-NEXT: <MCOperand Imm:305419896>
; MC-NEXT: <MCOperand Imm:1>>

        MOVE @0x12345678, @0x90abcdef
        MOVE @4294967295, @0, 1
        MOVE @0, *A1+
        MOVE @0x12345678, *B12+, 1
        MOVB @0, @1
