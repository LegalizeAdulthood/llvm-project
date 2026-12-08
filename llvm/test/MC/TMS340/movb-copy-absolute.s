; RUN: llvm-mc -triple=tms340 -mcpu=tms34010 -show-encoding %s | FileCheck %s --check-prefix=ENC
; RUN: echo 40 03 00 00 00 00 00 00 00 00 22 9c 22 ae 00 00 \
; RUN:      40 03 78 56 34 12 f0 de bc 9a e1 05 78 56 34 12 40 03 ff ff ff ff 00 00 00 00 \
; RUN:      40 03 00 00 00 00 ff ff ff ff 22 bc 00 00 00 00 40 03 01 00 00 80 01 00 01 00 \
; RUN:      40 03 04 03 02 01 08 07 06 05 \
; RUN:   | llvm-mc -triple=tms340 -mcpu=tms34010 -disassemble --hex > %t
; RUN: FileCheck %s --check-prefix=DIS < %t
; RUN: llvm-mc -triple=tms340 -mcpu=tms34010 -show-encoding < %t | FileCheck %s --check-prefix=ENC

; RUN: llvm-mc -triple=tms340 -mcpu=tms34020 -show-encoding %s | FileCheck %s --check-prefix=ENC
; RUN: echo 40 03 00 00 00 00 00 00 00 00 22 9c 22 ae 00 00 \
; RUN:      40 03 78 56 34 12 f0 de bc 9a e1 05 78 56 34 12 40 03 ff ff ff ff 00 00 00 00 \
; RUN:      40 03 00 00 00 00 ff ff ff ff 22 bc 00 00 00 00 40 03 01 00 00 80 01 00 01 00 \
; RUN:      40 03 04 03 02 01 08 07 06 05 \
; RUN:   | llvm-mc -triple=tms340 -mcpu=tms34020 -disassemble --hex > %t
; RUN: FileCheck %s --check-prefix=DIS < %t
; RUN: llvm-mc -triple=tms340 -mcpu=tms34020 -show-encoding < %t | FileCheck %s --check-prefix=ENC

; RUN: llvm-mc -triple=tms340 -show-inst %s | FileCheck %s --check-prefix=MC
; RUN: echo 40 03 78 56 34 12 f0 de bc 9a \
; RUN:   | llvm-mc -triple=tms340 -disassemble --hex -show-inst | FileCheck %s --check-prefix=MC

; MC:      MOVB @305419896, @2596069104{{.*}}<MCInst #{{[0-9]+}} MOVBaa
; MC-NEXT: <MCOperand Imm:2596069104>
; MC-NEXT: <MCOperand Imm:305419896>>

; TI puts the fixed opcode word before the source and destination
; bit addresses. Each address is stored with its low word first.

; ENC:      MOVB @0, @0{{.*}}encoding: [0x40,0x03,0x00,0x00,0x00,0x00,0x00,0x00,0x00,0x00]
; ENC-NEXT: MOVB *A1, *A2{{.*}}encoding: [0x22,0x9c]
; ENC-NEXT: MOVB *A1(0), A2{{.*}}encoding: [0x22,0xae,0x00,0x00]
; ENC-NEXT: MOVB @305419896, @2596069104{{.*}}encoding: [0x40,0x03,0x78,0x56,0x34,0x12,0xf0,0xde,0xbc,0x9a]
; ENC-NEXT: MOVB A1, @305419896{{.*}}encoding: [0xe1,0x05,0x78,0x56,0x34,0x12]
; ENC-NEXT: MOVB @4294967295, @0{{.*}}encoding: [0x40,0x03,0xff,0xff,0xff,0xff,0x00,0x00,0x00,0x00]
; ENC-NEXT: MOVB @0, @4294967295{{.*}}encoding: [0x40,0x03,0x00,0x00,0x00,0x00,0xff,0xff,0xff,0xff]
; ENC-NEXT: MOVB *A1(0), *A2(0){{.*}}encoding: [0x22,0xbc,0x00,0x00,0x00,0x00]
; ENC-NEXT: MOVB @2147483649, @65537{{.*}}encoding: [0x40,0x03,0x01,0x00,0x00,0x80,0x01,0x00,0x01,0x00]
; ENC-NEXT: MOVB @16909060, @84281096{{.*}}encoding: [0x40,0x03,0x04,0x03,0x02,0x01,0x08,0x07,0x06,0x05]

; DIS:      MOVB @0, @0{{$}}
; DIS-NEXT: MOVB *A1, *A2{{$}}
; DIS-NEXT: MOVB *A1(0), A2{{$}}
; DIS-NEXT: MOVB @305419896, @2596069104{{$}}
; DIS-NEXT: MOVB A1, @305419896{{$}}
; DIS-NEXT: MOVB @4294967295, @0{{$}}
; DIS-NEXT: MOVB @0, @4294967295{{$}}
; DIS-NEXT: MOVB *A1(0), *A2(0){{$}}
; DIS-NEXT: MOVB @2147483649, @65537{{$}}
; DIS-NEXT: MOVB @16909060, @84281096{{$}}

        MOVB @0, @0
        MOVB *A1, *A2
        MOVB *A1(0), A2
        movb @012345678h, @09ABCDEF0h
        MOVB A1, @305419896
        MOVB @0FFFFFFFFh, @0
        MOVB @0, @4294967295
        MOVB *A1(0), *A2(0)
        MOVB @((1 << 31) + 1), @(0x10000 + 1)
        MOVB @0x01020304, @0x05060708
