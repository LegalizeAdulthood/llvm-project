; RUN: llvm-mc -triple=tms340 -mcpu=tms34010 -show-encoding %s | FileCheck %s --check-prefix=ENC
; RUN: echo 81 0b 87 a9 cb ed 81 0b 87 a9 cb ed 9f 0b 00 00 00 00 90 0b 00 00 00 00 \
; RUN:      8f 0b ff ff ff 7f 93 0b ff ff ff ff a0 0b 01 00 00 00 b7 0b 01 80 00 00 \
; RUN:      b6 0b ff ff 00 00 af 0b ff ff ff ff c3 0b 00 00 00 80 d4 0b 01 00 00 80 \
; RUN:      c2 0b 00 00 00 00 \
; RUN:   | llvm-mc -triple=tms340 -mcpu=tms34010 -disassemble --hex > %t
; RUN: FileCheck %s --check-prefix=DIS < %t
; RUN: llvm-mc -triple=tms340 -mcpu=tms34010 -show-encoding < %t | FileCheck %s --check-prefix=ENC

; RUN: llvm-mc -triple=tms340 -mcpu=tms34020 -show-encoding %s | FileCheck %s --check-prefix=ENC
; RUN: echo 81 0b 87 a9 cb ed 81 0b 87 a9 cb ed 9f 0b 00 00 00 00 90 0b 00 00 00 00 \
; RUN:      8f 0b ff ff ff 7f 93 0b ff ff ff ff a0 0b 01 00 00 00 b7 0b 01 80 00 00 \
; RUN:      b6 0b ff ff 00 00 af 0b ff ff ff ff c3 0b 00 00 00 80 d4 0b 01 00 00 80 \
; RUN:      c2 0b 00 00 00 00 \
; RUN:   | llvm-mc -triple=tms340 -mcpu=tms34020 -disassemble --hex > %t
; RUN: FileCheck %s --check-prefix=DIS < %t
; RUN: llvm-mc -triple=tms340 -mcpu=tms34020 -show-encoding < %t | FileCheck %s --check-prefix=ENC

; RUN: llvm-mc -triple=tms340 -show-inst %s | FileCheck %s --check-prefix=MC
; RUN: echo 93 0b ff ff ff ff | llvm-mc -triple=tms340 -disassemble --hex \
; RUN:   -show-inst | FileCheck %s --check-prefix=MC

; MC:      ANDI 0, B3{{.*}}<MCInst #{{[0-9]+}} ANDI
; MC-NEXT: <MCOperand Reg:B3>
; MC-NEXT: <MCOperand Reg:B3>
; MC-NEXT: <MCOperand Imm:0>>

; TI's opcode diagrams place the immediate's low word before its high
; word. ANDI complements the literal. ANDNI takes the encoded bits as
; its literal, so it assembles to ANDI with the inverse mask.

; ENC:      ANDI 305419896, A1{{.*}}encoding: [0x81,0x0b,0x87,0xa9,0xcb,0xed]
; ENC-NEXT: ANDI 305419896, A1{{.*}}encoding: [0x81,0x0b,0x87,0xa9,0xcb,0xed]
; ENC-NEXT: ANDI -1, B15{{.*}}encoding: [0x9f,0x0b,0x00,0x00,0x00,0x00]
; ENC-NEXT: ANDI -1, B0{{.*}}encoding: [0x90,0x0b,0x00,0x00,0x00,0x00]
; ENC-NEXT: ANDI -2147483648, SP{{.*}}encoding: [0x8f,0x0b,0xff,0xff,0xff,0x7f]
; ENC-NEXT: ANDI 0, B3{{.*}}encoding: [0x93,0x0b,0xff,0xff,0xff,0xff]
; ENC-NEXT: ORI 1, A0{{.*}}encoding: [0xa0,0x0b,0x01,0x00,0x00,0x00]
; ENC-NEXT: ORI 32769, B7{{.*}}encoding: [0xb7,0x0b,0x01,0x80,0x00,0x00]
; ENC-NEXT: ORI 65535, B6{{.*}}encoding: [0xb6,0x0b,0xff,0xff,0x00,0x00]
; ENC-NEXT: ORI -1, SP{{.*}}encoding: [0xaf,0x0b,0xff,0xff,0xff,0xff]
; ENC-NEXT: XORI -2147483648, A3{{.*}}encoding: [0xc3,0x0b,0x00,0x00,0x00,0x80]
; ENC-NEXT: XORI -2147483647, B4{{.*}}encoding: [0xd4,0x0b,0x01,0x00,0x00,0x80]
; ENC-NEXT: XORI 0, A2{{.*}}encoding: [0xc2,0x0b,0x00,0x00,0x00,0x00]

; DIS:      ANDI 305419896, A1{{$}}
; DIS-NEXT: ANDI 305419896, A1{{$}}
; DIS-NEXT: ANDI -1, B15{{$}}
; DIS-NEXT: ANDI -1, B0{{$}}
; DIS-NEXT: ANDI -2147483648, SP{{$}}
; DIS-NEXT: ANDI 0, B3{{$}}
; DIS-NEXT: ORI 1, A0{{$}}
; DIS-NEXT: ORI 32769, B7{{$}}
; DIS-NEXT: ORI 65535, B6{{$}}
; DIS-NEXT: ORI -1, SP{{$}}
; DIS-NEXT: XORI -2147483648, A3{{$}}
; DIS-NEXT: XORI -2147483647, B4{{$}}
; DIS-NEXT: XORI 0, A2{{$}}

        ANDI 0x12345678, A1
        ANDNI 0EDCBA987h, A1
        ANDI 0FFFFFFFFh, B15
        ANDNI 0, B0
        ANDI -2147483648, A15
        ANDNI -1, B3
        ORI 1, A0
        ori (0x8000 + 1), b7
        ORI 0FFFFh, B6
        ORI 0FFFFFFFFh, SP
        XORI -2147483648, A3
        XORI 0x80000001, B4
        XORI 0, A2
