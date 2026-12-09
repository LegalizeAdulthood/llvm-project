; RUN: llvm-mc -triple=tms340 -mcpu=tms34010 -show-encoding %s | FileCheck %s --check-prefix=ENC
; RUN: echo 5f 0d 00 00 00 00 5f 0d 78 56 34 12 5f 0d ff ff ff ff 3c 09 | llvm-mc -triple=tms340 -mcpu=tms34010 -disassemble --hex > %t
; RUN: FileCheck %s --check-prefix=DIS < %t
; RUN: llvm-mc -triple=tms340 -mcpu=tms34010 -show-encoding < %t | FileCheck %s --check-prefix=ENC

; RUN: llvm-mc -triple=tms340 -mcpu=tms34020 -show-encoding %s | FileCheck %s --check-prefix=ENC
; RUN: echo 5f 0d 00 00 00 00 5f 0d 78 56 34 12 5f 0d ff ff ff ff 3c 09 | llvm-mc -triple=tms340 -mcpu=tms34020 -disassemble --hex > %t
; RUN: FileCheck %s --check-prefix=DIS < %t
; RUN: llvm-mc -triple=tms340 -mcpu=tms34020 -show-encoding < %t | FileCheck %s --check-prefix=ENC

; TI Call Subroutine - Absolute: 0x0d5f plus the low and high address words.

; ENC:      CALLA 0{{.*}}encoding: [0x5f,0x0d,0x00,0x00,0x00,0x00]
; ENC-NEXT: CALLA 305419896{{.*}}encoding: [0x5f,0x0d,0x78,0x56,0x34,0x12]
; ENC-NEXT: CALLA 4294967295{{.*}}encoding: [0x5f,0x0d,0xff,0xff,0xff,0xff]
; ENC-NEXT: CALL B12{{.*}}encoding: [0x3c,0x09]

; DIS:      CALLA 0{{$}}
; DIS-NEXT: CALLA 305419896{{$}}
; DIS-NEXT: CALLA 4294967295{{$}}
; DIS-NEXT: CALL B12{{$}}

        CALLA 0
        calla 0x12345678
        CALLA 4294967295
        CALL B12
