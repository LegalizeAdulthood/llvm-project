; RUN: llvm-mc -triple=tms340 -mcpu=tms34010 -show-encoding %s | FileCheck %s --check-prefix=ENC
; RUN: echo c0 01 40 09 00 03 | llvm-mc -triple=tms340 -mcpu=tms34010 -disassemble --hex > %t
; RUN: FileCheck %s --check-prefix=DIS < %t
; RUN: llvm-mc -triple=tms340 -mcpu=tms34010 -show-encoding < %t | FileCheck %s --check-prefix=ENC

; RUN: llvm-mc -triple=tms340 -mcpu=tms34020 -show-encoding %s | FileCheck %s --check-prefix=ENC
; RUN: echo c0 01 40 09 00 03 | llvm-mc -triple=tms340 -mcpu=tms34020 -disassemble --hex > %t
; RUN: FileCheck %s --check-prefix=DIS < %t
; RUN: llvm-mc -triple=tms340 -mcpu=tms34020 -show-encoding < %t | FileCheck %s --check-prefix=ENC

; ENC:      POPST{{.*}}encoding: [0xc0,0x01]
; ENC-NEXT: RETI{{.*}}encoding: [0x40,0x09]
; ENC-NEXT: NOP{{.*}}encoding: [0x00,0x03]

; DIS:      POPST{{$}}
; DIS-NEXT: RETI{{$}}
; DIS-NEXT: NOP{{$}}

        POPST
        reti
        NOP
