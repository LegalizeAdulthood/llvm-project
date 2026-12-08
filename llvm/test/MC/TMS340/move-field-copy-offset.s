; RUN: llvm-mc -triple=tms340 -mcpu=tms34010 -show-encoding %s | FileCheck %s --check-prefix=ENC
; RUN: echo 22 b8 00 80 ff 7f bc bb fe ff 34 12 85 d0 01 00 19 d3 00 80 22 bc 00 00 00 00 | llvm-mc -triple=tms340 -mcpu=tms34010 -disassemble --hex > %t
; RUN: FileCheck %s --check-prefix=DIS < %t
; RUN: llvm-mc -triple=tms340 -mcpu=tms34010 -show-encoding < %t | FileCheck %s --check-prefix=ENC
; RUN: llvm-mc -triple=tms340 -mcpu=tms34010 -show-inst %s | FileCheck %s --check-prefix=MC
; RUN: echo 22 b8 00 80 ff 7f bc bb fe ff 34 12 85 d0 01 00 19 d3 00 80 22 bc 00 00 00 00 | llvm-mc -triple=tms340 -mcpu=tms34010 -disassemble --hex -show-inst | FileCheck %s --check-prefix=MC

; RUN: llvm-mc -triple=tms340 -mcpu=tms34020 -show-encoding %s | FileCheck %s --check-prefix=ENC
; RUN: echo 22 b8 00 80 ff 7f bc bb fe ff 34 12 85 d0 01 00 19 d3 00 80 22 bc 00 00 00 00 | llvm-mc -triple=tms340 -mcpu=tms34020 -disassemble --hex > %t
; RUN: FileCheck %s --check-prefix=DIS < %t
; RUN: llvm-mc -triple=tms340 -mcpu=tms34020 -show-encoding < %t | FileCheck %s --check-prefix=ENC
; RUN: llvm-mc -triple=tms340 -mcpu=tms34020 -show-inst %s | FileCheck %s --check-prefix=MC
; RUN: echo 22 b8 00 80 ff 7f bc bb fe ff 34 12 85 d0 01 00 19 d3 00 80 22 bc 00 00 00 00 | llvm-mc -triple=tms340 -mcpu=tms34020 -disassemble --hex -show-inst | FileCheck %s --check-prefix=MC

; TI TMS34010 User's Guide, pp. 12-149 and 12-151, and
; TMS34020 User's Guide, p. 13-162.

; ENC:      MOVE *A1(-32768), *A2(32767), 0{{.*}}encoding: [0x22,0xb8,0x00,0x80,0xff,0x7f]
; ENC-NEXT: MOVE *B13(-2), *B12(4660), 1{{.*}}encoding: [0xbc,0xbb,0xfe,0xff,0x34,0x12]
; ENC-NEXT: MOVE *A4(1), *A5+, 0{{.*}}encoding: [0x85,0xd0,0x01,0x00]
; ENC-NEXT: MOVE *B8(-32768), *B9+, 1{{.*}}encoding: [0x19,0xd3,0x00,0x80]
; ENC-NEXT: MOVB *A1(0), *A2(0){{.*}}encoding: [0x22,0xbc,0x00,0x00,0x00,0x00]

; DIS:      MOVE *A1(-32768), *A2(32767), 0{{$}}
; DIS-NEXT: MOVE *B13(-2), *B12(4660), 1{{$}}
; DIS-NEXT: MOVE *A4(1), *A5+, 0{{$}}
; DIS-NEXT: MOVE *B8(-32768), *B9+, 1{{$}}
; DIS-NEXT: MOVB *A1(0), *A2(0){{$}}

; MC:      MOVE *B13(-2), *B12(4660), 1{{.*}}<MCInst #{{[0-9]+}} MOVEmomo
; MC-NEXT: <MCOperand Reg:B12>
; MC-NEXT: <MCOperand Reg:B13>
; MC-NEXT: <MCOperand Imm:-2>
; MC-NEXT: <MCOperand Imm:4660>
; MC-NEXT: <MCOperand Imm:1>>
; MC:      MOVE *B8(-32768), *B9+, 1{{.*}}<MCInst #{{[0-9]+}} MOVEmomp
; MC-NEXT: <MCOperand Reg:B9>
; MC-NEXT: <MCOperand Reg:B9>
; MC-NEXT: <MCOperand Reg:B8>
; MC-NEXT: <MCOperand Imm:-32768>
; MC-NEXT: <MCOperand Imm:1>>

        MOVE *A1(-32768), *A2(32767)
        MOVE *B13(-2), *B12(4660), 1
        MOVE *A4(1), *A5+
        MOVE *B8(-32768), *B9+, 1
        MOVB *A1(0), *A2(0)
