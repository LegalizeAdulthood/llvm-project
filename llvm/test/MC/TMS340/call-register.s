; RUN: llvm-mc -triple=tms340 -mcpu=tms34010 -show-encoding %s | FileCheck %s --check-prefix=ENC
; RUN: echo 20 09 3e 09 2f 09 3f 09 7f 01 | llvm-mc -triple=tms340 -mcpu=tms34010 -disassemble --hex > %t
; RUN: FileCheck %s --check-prefix=DIS < %t
; RUN: llvm-mc -triple=tms340 -mcpu=tms34010 -show-encoding < %t | FileCheck %s --check-prefix=ENC

; RUN: llvm-mc -triple=tms340 -mcpu=tms34020 -show-encoding %s | FileCheck %s --check-prefix=ENC
; RUN: echo 20 09 3e 09 2f 09 3f 09 7f 01 | llvm-mc -triple=tms340 -mcpu=tms34020 -disassemble --hex > %t
; RUN: FileCheck %s --check-prefix=DIS < %t
; RUN: llvm-mc -triple=tms340 -mcpu=tms34020 -show-encoding < %t | FileCheck %s --check-prefix=ENC

; TI Call Subroutine - Indirect: 00001001001 R SSSS.

; ENC:      CALL A0{{.*}}encoding: [0x20,0x09]
; ENC-NEXT: CALL B14{{.*}}encoding: [0x3e,0x09]
; ENC-NEXT: CALL SP{{.*}}encoding: [0x2f,0x09]
; ENC-NEXT: CALL B15{{.*}}encoding: [0x3f,0x09]
; ENC-NEXT: JUMP B15{{.*}}encoding: [0x7f,0x01]

; DIS:      CALL A0{{$}}
; DIS-NEXT: CALL B14{{$}}
; DIS-NEXT: CALL SP{{$}}
; DIS-NEXT: CALL B15{{$}}
; DIS-NEXT: JUMP B15{{$}}

        CALL A0
        call b14
        CALL A15
        CALL B15
        JUMP B15
