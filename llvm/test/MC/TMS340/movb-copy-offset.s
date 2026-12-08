; RUN: llvm-mc -triple=tms340 -mcpu=tms34010 -show-encoding %s | FileCheck %s --check-prefix=ENC
; RUN: echo 22 bc 00 00 00 00 22 9c 22 ac 00 00 22 ae 00 00 \
; RUN:      e1 09 78 56 34 12 bc bd 00 80 ff 7f 19 bd ff 7f 00 80 f4 bd 00 00 09 00 \
; RUN:      7f bc ff ff 00 00 e0 bd 34 12 fe ff 43 bc 08 00 00 00 \
; RUN:   | llvm-mc -triple=tms340 -mcpu=tms34010 -disassemble --hex > %t
; RUN: FileCheck %s --check-prefix=DIS < %t
; RUN: llvm-mc -triple=tms340 -mcpu=tms34010 -show-encoding < %t | FileCheck %s --check-prefix=ENC

; RUN: llvm-mc -triple=tms340 -mcpu=tms34020 -show-encoding %s | FileCheck %s --check-prefix=ENC
; RUN: echo 22 bc 00 00 00 00 22 9c 22 ac 00 00 22 ae 00 00 \
; RUN:      e1 09 78 56 34 12 bc bd 00 80 ff 7f 19 bd ff 7f 00 80 f4 bd 00 00 09 00 \
; RUN:      7f bc ff ff 00 00 e0 bd 34 12 fe ff 43 bc 08 00 00 00 \
; RUN:   | llvm-mc -triple=tms340 -mcpu=tms34020 -disassemble --hex > %t
; RUN: FileCheck %s --check-prefix=DIS < %t
; RUN: llvm-mc -triple=tms340 -mcpu=tms34020 -show-encoding < %t | FileCheck %s --check-prefix=ENC

; RUN: llvm-mc -triple=tms340 -show-inst %s | FileCheck %s --check-prefix=MC
; RUN: echo bc bd 00 80 ff 7f | llvm-mc -triple=tms340 -disassemble --hex \
; RUN:   -show-inst | FileCheck %s --check-prefix=MC

; MC:      MOVB *B13(-32768), *B12(32767){{.*}}<MCInst #{{[0-9]+}} MOVBmomo
; MC-NEXT: <MCOperand Reg:B12>
; MC-NEXT: <MCOperand Reg:B13>
; MC-NEXT: <MCOperand Imm:-32768>
; MC-NEXT: <MCOperand Imm:32767>>

; TI places SSSS R DDDD in the low nine bits of the first word,
; the source displacement in the second word, and the destination
; displacement in the third word. Explicit zero offsets use this form.

; ENC:      MOVB *A1(0), *A2(0){{.*}}encoding: [0x22,0xbc,0x00,0x00,0x00,0x00]
; ENC-NEXT: MOVB *A1, *A2{{.*}}encoding: [0x22,0x9c]
; ENC-NEXT: MOVB A1, *A2(0){{.*}}encoding: [0x22,0xac,0x00,0x00]
; ENC-NEXT: MOVB *A1(0), A2{{.*}}encoding: [0x22,0xae,0x00,0x00]
; ENC-NEXT: MOVI 305419896, A1{{.*}}encoding: [0xe1,0x09,0x78,0x56,0x34,0x12]
; ENC-NEXT: MOVB *B13(-32768), *B12(32767){{.*}}encoding: [0xbc,0xbd,0x00,0x80,0xff,0x7f]
; ENC-NEXT: MOVB *B8(32767), *B9(-32768){{.*}}encoding: [0x19,0xbd,0xff,0x7f,0x00,0x80]
; ENC-NEXT: MOVB *B15(0), *B4(9){{.*}}encoding: [0xf4,0xbd,0x00,0x00,0x09,0x00]
; ENC-NEXT: MOVB *B3(-1), *B15(0){{.*}}encoding: [0x7f,0xbc,0xff,0xff,0x00,0x00]
; ENC-NEXT: MOVB *SP(4660), *A0(-2){{.*}}encoding: [0xe0,0xbd,0x34,0x12,0xfe,0xff]
; ENC-NEXT: MOVB *A2(8), *A3(0){{.*}}encoding: [0x43,0xbc,0x08,0x00,0x00,0x00]

; DIS:      MOVB *A1(0), *A2(0){{$}}
; DIS-NEXT: MOVB *A1, *A2{{$}}
; DIS-NEXT: MOVB A1, *A2(0){{$}}
; DIS-NEXT: MOVB *A1(0), A2{{$}}
; DIS-NEXT: MOVI 305419896, A1{{$}}
; DIS-NEXT: MOVB *B13(-32768), *B12(32767){{$}}
; DIS-NEXT: MOVB *B8(32767), *B9(-32768){{$}}
; DIS-NEXT: MOVB *B15(0), *B4(9){{$}}
; DIS-NEXT: MOVB *B3(-1), *B15(0){{$}}
; DIS-NEXT: MOVB *SP(4660), *A0(-2){{$}}
; DIS-NEXT: MOVB *A2(8), *A3(0){{$}}

        MOVB *A1(0), *A2(0)
        MOVB *A1, *A2
        MOVB A1, *A2(0)
        MOVB *A1(0), A2
        MOVI 305419896, A1
        movb * b13(-32768), * b12(32767)
        MOVB *B8(32767), *B9(-32768)
        MOVB *SP(0), *B4(9)
        MOVB *B3(-1), *SP(0)
        MOVB *A15(01234h), *A0(-2)
        MOVB *A2(3 + 5), *A3(1 - 1)
