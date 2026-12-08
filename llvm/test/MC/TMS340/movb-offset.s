; RUN: llvm-mc -triple=tms340 -mcpu=tms34010 -show-encoding %s | FileCheck %s --check-prefix=ENC
; RUN: echo 22 ac 00 00 22 8c 22 ae 00 00 43 8e bc ad 00 80 19 af ff 7f \
; RUN:      f4 ad 09 00 7f ae ff ff 85 ac ff 7f 85 ae 00 80 0f ac 34 12 f1 af 08 00 \
; RUN:   | llvm-mc -triple=tms340 -mcpu=tms34010 -disassemble --hex > %t
; RUN: FileCheck %s --check-prefix=DIS < %t
; RUN: llvm-mc -triple=tms340 -mcpu=tms34010 -show-encoding < %t | FileCheck %s --check-prefix=ENC

; RUN: llvm-mc -triple=tms340 -mcpu=tms34020 -show-encoding %s | FileCheck %s --check-prefix=ENC
; RUN: echo 22 ac 00 00 22 8c 22 ae 00 00 43 8e bc ad 00 80 19 af ff 7f \
; RUN:      f4 ad 09 00 7f ae ff ff 85 ac ff 7f 85 ae 00 80 0f ac 34 12 f1 af 08 00 \
; RUN:   | llvm-mc -triple=tms340 -mcpu=tms34020 -disassemble --hex > %t
; RUN: FileCheck %s --check-prefix=DIS < %t
; RUN: llvm-mc -triple=tms340 -mcpu=tms34020 -show-encoding < %t | FileCheck %s --check-prefix=ENC

; RUN: llvm-mc -triple=tms340 -show-inst %s | FileCheck %s --check-prefix=MC
; RUN: echo bc ad 00 80 19 af ff 7f | llvm-mc -triple=tms340 -disassemble --hex \
; RUN:   -show-inst | FileCheck %s --check-prefix=MC

; MC:      MOVB B13, *B12(-32768){{.*}}<MCInst #{{[0-9]+}} MOVBrmo
; MC-NEXT: <MCOperand Reg:B12>
; MC-NEXT: <MCOperand Reg:B13>
; MC-NEXT: <MCOperand Imm:-32768>>
; MC:      MOVB *B8(32767), B9{{.*}}<MCInst #{{[0-9]+}} MOVBmor
; MC-NEXT: <MCOperand Reg:B9>
; MC-NEXT: <MCOperand Reg:B8>
; MC-NEXT: <MCOperand Imm:32767>>

; The TI diagrams put SSSS R DDDD in the low nine bits of the first
; word and the signed bit displacement in the second word.

; ENC:      MOVB A1, *A2(0){{.*}}encoding: [0x22,0xac,0x00,0x00]
; ENC-NEXT: MOVB A1, *A2{{.*}}encoding: [0x22,0x8c]
; ENC-NEXT: MOVB *A1(0), A2{{.*}}encoding: [0x22,0xae,0x00,0x00]
; ENC-NEXT: MOVB *A2, A3{{.*}}encoding: [0x43,0x8e]
; ENC-NEXT: MOVB B13, *B12(-32768){{.*}}encoding: [0xbc,0xad,0x00,0x80]
; ENC-NEXT: MOVB *B8(32767), B9{{.*}}encoding: [0x19,0xaf,0xff,0x7f]
; ENC-NEXT: MOVB B15, *B4(9){{.*}}encoding: [0xf4,0xad,0x09,0x00]
; ENC-NEXT: MOVB *B3(-1), B15{{.*}}encoding: [0x7f,0xae,0xff,0xff]
; ENC-NEXT: MOVB A4, *A5(32767){{.*}}encoding: [0x85,0xac,0xff,0x7f]
; ENC-NEXT: MOVB *A4(-32768), A5{{.*}}encoding: [0x85,0xae,0x00,0x80]
; ENC-NEXT: MOVB A0, *SP(4660){{.*}}encoding: [0x0f,0xac,0x34,0x12]
; ENC-NEXT: MOVB *B15(8), B1{{.*}}encoding: [0xf1,0xaf,0x08,0x00]

; DIS:      MOVB A1, *A2(0){{$}}
; DIS-NEXT: MOVB A1, *A2{{$}}
; DIS-NEXT: MOVB *A1(0), A2{{$}}
; DIS-NEXT: MOVB *A2, A3{{$}}
; DIS-NEXT: MOVB B13, *B12(-32768){{$}}
; DIS-NEXT: MOVB *B8(32767), B9{{$}}
; DIS-NEXT: MOVB B15, *B4(9){{$}}
; DIS-NEXT: MOVB *B3(-1), B15{{$}}
; DIS-NEXT: MOVB A4, *A5(32767){{$}}
; DIS-NEXT: MOVB *A4(-32768), A5{{$}}
; DIS-NEXT: MOVB A0, *SP(4660){{$}}
; DIS-NEXT: MOVB *B15(8), B1{{$}}

        MOVB A1, *A2(0)
        MOVB A1, *A2
        MOVB *A1(0), A2
        MOVB *A2, A3
        movb b13, * b12(-32768)
        MOVB *B8(32767), B9
        MOVB SP, *B4(9)
        MOVB *B3(-1), SP
        MOVB A4, *A5(32767)
        MOVB *A4(-32768), A5
        MOVB A0, *A15(01234h)
        MOVB *SP(3 + 5), B1
