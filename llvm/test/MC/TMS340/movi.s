; RUN: llvm-mc -triple=tms340 -mcpu=tms34010 -show-encoding -verify %s | FileCheck %s --check-prefix=ENC
; RUN: echo c0 09 ff 7f de 09 00 80 f3 09 00 80 00 00 ef 09 ff 7f ff ff \
; RUN:   e1 09 01 00 00 00 ff 09 ff ff 00 00 e2 09 ff ff ff ff f0 09 00 00 00 80 \
; RUN:   ee 09 ff ff ff ff f1 09 78 56 34 12 cf 09 ff ff d2 09 00 00 e3 09 01 b1 00 00 b3 18 \
; RUN:   | llvm-mc -triple=tms340 -mcpu=tms34010 -disassemble --hex > %t
; RUN: FileCheck %s --check-prefix=DIS < %t
; RUN: llvm-mc -triple=tms340 -mcpu=tms34010 -show-encoding < %t | FileCheck %s --check-prefix=ENC

; RUN: llvm-mc -triple=tms340 -mcpu=tms34020 -show-encoding -verify %s | FileCheck %s --check-prefix=ENC
; RUN: echo c0 09 ff 7f de 09 00 80 f3 09 00 80 00 00 ef 09 ff 7f ff ff \
; RUN:   e1 09 01 00 00 00 ff 09 ff ff 00 00 e2 09 ff ff ff ff f0 09 00 00 00 80 \
; RUN:   ee 09 ff ff ff ff f1 09 78 56 34 12 cf 09 ff ff d2 09 00 00 e3 09 01 b1 00 00 b3 18 \
; RUN:   | llvm-mc -triple=tms340 -mcpu=tms34020 -disassemble --hex > %t
; RUN: FileCheck %s --check-prefix=DIS < %t
; RUN: llvm-mc -triple=tms340 -mcpu=tms34020 -show-encoding < %t | FileCheck %s --check-prefix=ENC

; TI TMS34010 User's Guide, pp. 12-159--12-160, and TMS34020 User's Guide,
; pp. 13-167--13-168. The opcode words are 09C0h and 09E0h plus the
; five-bit register encoding. The extension words are low word first.
; MOVK at the end checks that decoding consumes the correct number of bytes.

; ENC:      MOVI 32767, A0, W{{.*}}encoding: [0xc0,0x09,0xff,0x7f]
; ENC-NEXT: MOVI -32768, B14, W{{.*}}encoding: [0xde,0x09,0x00,0x80]
; ENC-NEXT: MOVI 32768, B3{{.*}}encoding: [0xf3,0x09,0x00,0x80,0x00,0x00]
; ENC-NEXT: MOVI -32769, SP{{.*}}encoding: [0xef,0x09,0xff,0x7f,0xff,0xff]
; ENC-NEXT: MOVI 1, A1, L{{.*}}encoding: [0xe1,0x09,0x01,0x00,0x00,0x00]
; ENC-NEXT: MOVI 65535, B15{{.*}}encoding: [0xff,0x09,0xff,0xff,0x00,0x00]
; ENC-NEXT: MOVI -1, A2, L{{.*}}encoding: [0xe2,0x09,0xff,0xff,0xff,0xff]
; ENC-NEXT: MOVI -2147483648, B0{{.*}}encoding: [0xf0,0x09,0x00,0x00,0x00,0x80]
; ENC-NEXT: MOVI -1, A14, L{{.*}}encoding: [0xee,0x09,0xff,0xff,0xff,0xff]
; ENC-NEXT: MOVI 305419896, B1{{.*}}encoding: [0xf1,0x09,0x78,0x56,0x34,0x12]
; ENC-NEXT: MOVI -1, SP, W{{.*}}encoding: [0xcf,0x09,0xff,0xff]
; ENC-NEXT: MOVI 0, B2, W{{.*}}encoding: [0xd2,0x09,0x00,0x00]
; ENC-NEXT: MOVI 45313, A3{{.*}}encoding: [0xe3,0x09,0x01,0xb1,0x00,0x00]
; ENC-NEXT: MOVK 5, B3{{.*}}encoding: [0xb3,0x18]

; DIS:      MOVI 32767, A0, W{{$}}
; DIS-NEXT: MOVI -32768, B14, W{{$}}
; DIS-NEXT: MOVI 32768, B3{{$}}
; DIS-NEXT: MOVI -32769, SP{{$}}
; DIS-NEXT: MOVI 1, A1, L{{$}}
; DIS-NEXT: MOVI 65535, B15{{$}}
; DIS-NEXT: MOVI -1, A2, L{{$}}
; DIS-NEXT: MOVI -2147483648, B0{{$}}
; DIS-NEXT: MOVI -1, A14, L{{$}}
; DIS-NEXT: MOVI 305419896, B1{{$}}
; DIS-NEXT: MOVI -1, SP, W{{$}}
; DIS-NEXT: MOVI 0, B2, W{{$}}
; DIS-NEXT: MOVI 45313, A3{{$}}
; DIS-NEXT: MOVK 5, B3{{$}}

        MOVI 7FFFh, A0
        MOVI -32768, B14
        MOVI 8000h, B3
        MOVI -32769, A15
        MOVI 1, A1, l
        MOVI 0FFFFh, B15
        MOVI 0FFFFh, A2, L
        MOVI -2147483648, B0
        MOVI 0FFFFFFFFh, A14
        MOVI 12345678h, B1
        MOVI -1, SP, w
; expected-warning@+1 {{MOVI immediate truncated to 16 bits}}
        MOVI 10000h, B2, W
        MOVI 0B101h, A3
        MOVK 0b101, B3
