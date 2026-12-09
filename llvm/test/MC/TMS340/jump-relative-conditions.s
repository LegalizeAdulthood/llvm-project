; RUN: llvm-mc -triple=tms340 -mcpu=tms34010 -show-encoding %s | FileCheck %s --check-prefix=ENC

; RUN: llvm-mc -triple=tms340 -mcpu=tms34020 -show-encoding %s | FileCheck %s --check-prefix=ENC

; SPVU001A 12.3 and SPVU019 13.2: word 1100cccc dddddddd.
; A short displacement of one word targets PC+32 bits. A long
; displacement of zero targets the same address from the second word.

        JRUC $+32
        JRUC $+32, L
        JRP $+32
        JRP $+32, L
        JRLS $+32
        JRLS $+32, L
        JRHI $+32
        JRHI $+32, L
        JRLT $+32
        JRLT $+32, L
        JRGE $+32
        JRGE $+32, L
        JRLE $+32
        JRLE $+32, L
        JRGT $+32
        JRGT $+32, L
        JRLO $+32
        JRLO $+32, L
        JRHS $+32
        JRHS $+32, L
        JREQ $+32
        JREQ $+32, L
        JRNE $+32
        JRNE $+32, L
        JRV $+32
        JRV $+32, L
        JRNV $+32
        JRNV $+32, L
        JRN $+32
        JRN $+32, L
        JRNN $+32
        JRNN $+32, L

; ENC:      JRUC $+32{{.*}}encoding: [0x01,0xc0]
; ENC-NEXT: JRUC $+32, L{{.*}}encoding: [0x00,0xc0,0x00,0x00]
; ENC-NEXT: JRP $+32{{.*}}encoding: [0x01,0xc1]
; ENC-NEXT: JRP $+32, L{{.*}}encoding: [0x00,0xc1,0x00,0x00]
; ENC-NEXT: JRLS $+32{{.*}}encoding: [0x01,0xc2]
; ENC-NEXT: JRLS $+32, L{{.*}}encoding: [0x00,0xc2,0x00,0x00]
; ENC-NEXT: JRHI $+32{{.*}}encoding: [0x01,0xc3]
; ENC-NEXT: JRHI $+32, L{{.*}}encoding: [0x00,0xc3,0x00,0x00]
; ENC-NEXT: JRLT $+32{{.*}}encoding: [0x01,0xc4]
; ENC-NEXT: JRLT $+32, L{{.*}}encoding: [0x00,0xc4,0x00,0x00]
; ENC-NEXT: JRGE $+32{{.*}}encoding: [0x01,0xc5]
; ENC-NEXT: JRGE $+32, L{{.*}}encoding: [0x00,0xc5,0x00,0x00]
; ENC-NEXT: JRLE $+32{{.*}}encoding: [0x01,0xc6]
; ENC-NEXT: JRLE $+32, L{{.*}}encoding: [0x00,0xc6,0x00,0x00]
; ENC-NEXT: JRGT $+32{{.*}}encoding: [0x01,0xc7]
; ENC-NEXT: JRGT $+32, L{{.*}}encoding: [0x00,0xc7,0x00,0x00]
; ENC-NEXT: JRLO $+32{{.*}}encoding: [0x01,0xc8]
; ENC-NEXT: JRLO $+32, L{{.*}}encoding: [0x00,0xc8,0x00,0x00]
; ENC-NEXT: JRHS $+32{{.*}}encoding: [0x01,0xc9]
; ENC-NEXT: JRHS $+32, L{{.*}}encoding: [0x00,0xc9,0x00,0x00]
; ENC-NEXT: JREQ $+32{{.*}}encoding: [0x01,0xca]
; ENC-NEXT: JREQ $+32, L{{.*}}encoding: [0x00,0xca,0x00,0x00]
; ENC-NEXT: JRNE $+32{{.*}}encoding: [0x01,0xcb]
; ENC-NEXT: JRNE $+32, L{{.*}}encoding: [0x00,0xcb,0x00,0x00]
; ENC-NEXT: JRV $+32{{.*}}encoding: [0x01,0xcc]
; ENC-NEXT: JRV $+32, L{{.*}}encoding: [0x00,0xcc,0x00,0x00]
; ENC-NEXT: JRNV $+32{{.*}}encoding: [0x01,0xcd]
; ENC-NEXT: JRNV $+32, L{{.*}}encoding: [0x00,0xcd,0x00,0x00]
; ENC-NEXT: JRN $+32{{.*}}encoding: [0x01,0xce]
; ENC-NEXT: JRN $+32, L{{.*}}encoding: [0x00,0xce,0x00,0x00]
; ENC-NEXT: JRNN $+32{{.*}}encoding: [0x01,0xcf]
; ENC-NEXT: JRNN $+32, L{{.*}}encoding: [0x00,0xcf,0x00,0x00]
