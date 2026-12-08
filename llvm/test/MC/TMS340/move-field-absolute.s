; RUN: llvm-mc -triple=tms340 -mcpu=tms34010 -show-encoding %s | FileCheck %s --check-prefix=ENC
; RUN: echo 81 05 00 00 00 00 9d 07 78 56 34 12 a2 05 ff ff ff ff bc 07 03 00 00 00 fc 07 03 00 00 00 | llvm-mc -triple=tms340 -mcpu=tms34010 -disassemble --hex > %t
; RUN: FileCheck %s --check-prefix=DIS < %t
; RUN: llvm-mc -triple=tms340 -mcpu=tms34010 -show-encoding < %t | FileCheck %s --check-prefix=ENC

; RUN: llvm-mc -triple=tms340 -mcpu=tms34020 -show-encoding %s | FileCheck %s --check-prefix=ENC
; RUN: echo 81 05 00 00 00 00 9d 07 78 56 34 12 a2 05 ff ff ff ff bc 07 03 00 00 00 fc 07 03 00 00 00 | llvm-mc -triple=tms340 -mcpu=tms34020 -disassemble --hex > %t
; RUN: FileCheck %s --check-prefix=DIS < %t
; RUN: llvm-mc -triple=tms340 -mcpu=tms34020 -show-encoding < %t | FileCheck %s --check-prefix=ENC

; TI TMS34010 User's Guide, pp. 12-134 and 12-153, and
; TMS34020 User's Guide, pp. 13-160 and 13-162.

; ENC:      MOVE A1, @0, 0{{.*}}encoding: [0x81,0x05,0x00,0x00,0x00,0x00]
; ENC-NEXT: MOVE B13, @305419896, 1{{.*}}encoding: [0x9d,0x07,0x78,0x56,0x34,0x12]
; ENC-NEXT: MOVE @4294967295, A2, 0{{.*}}encoding: [0xa2,0x05,0xff,0xff,0xff,0xff]
; ENC-NEXT: MOVE @3, B12, 1{{.*}}encoding: [0xbc,0x07,0x03,0x00,0x00,0x00]
; ENC-NEXT: MOVB @3, B12{{.*}}encoding: [0xfc,0x07,0x03,0x00,0x00,0x00]

; DIS:      MOVE A1, @0, 0{{$}}
; DIS-NEXT: MOVE B13, @305419896, 1{{$}}
; DIS-NEXT: MOVE @4294967295, A2, 0{{$}}
; DIS-NEXT: MOVE @3, B12, 1{{$}}
; DIS-NEXT: MOVB @3, B12{{$}}

        MOVE A1, @0
        MOVE B13, @0x12345678, 1
        MOVE @4294967295, A2
        MOVE @(1+2), B12, 1
        MOVB @3, B12
