; RUN: llvm-mc -triple=tms340 -mcpu=tms34010 -show-encoding %s | FileCheck %s --check-prefix=ENC
; RUN: echo 01 4c d0 4d ce 4f 1e 4e ef 4d ff 4f 0f 4e fe 4d | llvm-mc -triple=tms340 -mcpu=tms34010 -disassemble --hex > %t
; RUN: FileCheck %s --check-prefix=DIS < %t
; RUN: llvm-mc -triple=tms340 -mcpu=tms34010 -show-encoding < %t | FileCheck %s --check-prefix=ENC

; RUN: llvm-mc -triple=tms340 -mcpu=tms34020 -show-encoding %s | FileCheck %s --check-prefix=ENC
; RUN: echo 01 4c d0 4d ce 4f 1e 4e ef 4d ff 4f 0f 4e fe 4d | llvm-mc -triple=tms340 -mcpu=tms34020 -disassemble --hex > %t
; RUN: FileCheck %s --check-prefix=DIS < %t
; RUN: llvm-mc -triple=tms340 -mcpu=tms34020 -show-encoding < %t | FileCheck %s --check-prefix=ENC

; TI TMS34010 User's Guide (1988), p. 12-126, and TMS34020 User's Guide
; (August 1990), p. 13-158: 0100 11MS SSSR DDDD.
; R is the source bank. M is set when the destination bank differs.

; ENC:      MOVE A0, A1{{.*}}encoding: [0x01,0x4c]
; ENC-NEXT: MOVE B14, B0{{.*}}encoding: [0xd0,0x4d]
; ENC-NEXT: MOVE A14, B14{{.*}}encoding: [0xce,0x4f]
; ENC-NEXT: MOVE B0, A14{{.*}}encoding: [0x1e,0x4e]
; ENC-NEXT: MOVE SP, SP{{.*}}encoding: [0xef,0x4d]
; ENC-NEXT: MOVE B15, SP{{.*}}encoding: [0xff,0x4f]
; ENC-NEXT: MOVE A0, B15{{.*}}encoding: [0x0f,0x4e]
; ENC-NEXT: MOVE B15, B14{{.*}}encoding: [0xfe,0x4d]

; DIS:      MOVE A0, A1{{$}}
; DIS-NEXT: MOVE B14, B0{{$}}
; DIS-NEXT: MOVE A14, B14{{$}}
; DIS-NEXT: MOVE B0, A14{{$}}
; DIS-NEXT: MOVE SP, SP{{$}}
; DIS-NEXT: MOVE B15, SP{{$}}
; DIS-NEXT: MOVE A0, B15{{$}}
; DIS-NEXT: MOVE B15, B14{{$}}

        MOVE A0, A1
        move b14, b0
        MOVE A14, B14
        MOVE B0, A14
        MOVE A15, SP
        MOVE B15, A15
        MOVE A0, B15
        MOVE B15, B14
