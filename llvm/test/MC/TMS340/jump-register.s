; RUN: llvm-mc -triple=tms340 -mcpu=tms34010 -show-encoding %s | FileCheck %s --check-prefix=ENC
; RUN: echo 60 01 7e 01 6f 01 7f 01 | llvm-mc -triple=tms340 -mcpu=tms34010 -disassemble --hex > %t
; RUN: FileCheck %s --check-prefix=DIS < %t
; RUN: llvm-mc -triple=tms340 -mcpu=tms34010 -show-encoding < %t | FileCheck %s --check-prefix=ENC

; RUN: llvm-mc -triple=tms340 -mcpu=tms34020 -show-encoding %s | FileCheck %s --check-prefix=ENC
; RUN: echo 60 01 7e 01 6f 01 7f 01 | llvm-mc -triple=tms340 -mcpu=tms34020 -disassemble --hex > %t
; RUN: FileCheck %s --check-prefix=DIS < %t
; RUN: llvm-mc -triple=tms340 -mcpu=tms34020 -show-encoding < %t | FileCheck %s --check-prefix=ENC

; TI processor manuals, Jump Indirect: 00000001011 R SSSS.

; ENC:      JUMP A0{{.*}}encoding: [0x60,0x01]
; ENC-NEXT: JUMP B14{{.*}}encoding: [0x7e,0x01]
; ENC-NEXT: JUMP SP{{.*}}encoding: [0x6f,0x01]
; ENC-NEXT: JUMP B15{{.*}}encoding: [0x7f,0x01]

; DIS:      JUMP A0{{$}}
; DIS-NEXT: JUMP B14{{$}}
; DIS-NEXT: JUMP SP{{$}}
; DIS-NEXT: JUMP B15{{$}}

        JUMP A0
        jump b14
        JUMP A15
        JUMP B15
