; RUN: llvm-mc -triple=tms340 -mcpu=tms34010 -show-encoding %s | FileCheck %s --check-prefix=ENC
; RUN: echo ff c0 01 ca 7f cb 81 cf 00 c8 7f ff 00 c8 7f 00 00 c5 00 80 00 c7 ff 7f 00 ca 00 00 00 03 80 ca 00 00 00 00 | llvm-mc -triple=tms340 -mcpu=tms34010 -disassemble --hex > %t
; RUN: FileCheck %s --check-prefix=DIS < %t
; RUN: llvm-mc -triple=tms340 -mcpu=tms34010 -show-encoding < %t | FileCheck %s --check-prefix=ENC

; RUN: llvm-mc -triple=tms340 -mcpu=tms34020 -show-encoding %s | FileCheck %s --check-prefix=ENC
; RUN: echo ff c0 01 ca 7f cb 81 cf 00 c8 7f ff 00 c8 7f 00 00 c5 00 80 00 c7 ff 7f 00 ca 00 00 00 03 80 ca 00 00 00 00 | llvm-mc -triple=tms340 -mcpu=tms34020 -disassemble --hex > %t
; RUN: FileCheck %s --check-prefix=DIS < %t
; RUN: llvm-mc -triple=tms340 -mcpu=tms34020 -show-encoding < %t | FileCheck %s --check-prefix=ENC

; TI JRcc: opcode word 1100 CCCC dddddddd, or a zero low byte
; followed by a signed 16-bit word displacement.

; ENC:      JRUC ${{.*}}encoding: [0xff,0xc0]
; ENC-NEXT: JREQ $+32{{.*}}encoding: [0x01,0xca]
; ENC-NEXT: JRNE $+2048{{.*}}encoding: [0x7f,0xcb]
; ENC-NEXT: JRNN $-2016{{.*}}encoding: [0x81,0xcf]
; ENC-NEXT: JRLO $-2032, L{{.*}}encoding: [0x00,0xc8,0x7f,0xff]
; ENC-NEXT: JRLO $+2064, L{{.*}}encoding: [0x00,0xc8,0x7f,0x00]
; ENC-NEXT: JRGE $-524256, L{{.*}}encoding: [0x00,0xc5,0x00,0x80]
; ENC-NEXT: JRGT $+524304, L{{.*}}encoding: [0x00,0xc7,0xff,0x7f]
; ENC-NEXT: JREQ $+32, L{{.*}}encoding: [0x00,0xca,0x00,0x00]
; ENC-NEXT: NOP{{.*}}encoding: [0x00,0x03]
; ENC-NEXT: JAEQ 0{{.*}}encoding: [0x80,0xca,0x00,0x00,0x00,0x00]

; DIS:      JRUC ${{$}}
; DIS-NEXT: JREQ $+32{{$}}
; DIS-NEXT: JRNE $+2048{{$}}
; DIS-NEXT: JRNN $-2016{{$}}
; DIS-NEXT: JRLO $-2032, L{{$}}
; DIS-NEXT: JRLO $+2064, L{{$}}
; DIS-NEXT: JRGE $-524256, L{{$}}
; DIS-NEXT: JRGT $+524304, L{{$}}
; DIS-NEXT: JREQ $+32, L{{$}}
; DIS-NEXT: NOP{{$}}
; DIS-NEXT: JAEQ 0{{$}}

        JRUC $
        JREQ $+32
        JRNE $+2048
        JRNN $-2016
        JRLO $-2032
        JRLO $+2064
        JRGE $-524256
        JRGT $+524304
        JRYZ $+32, L
        JRNV $+16
        JAEQ 0
