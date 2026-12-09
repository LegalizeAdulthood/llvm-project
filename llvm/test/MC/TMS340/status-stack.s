; RUN: llvm-mc -triple=tms340 -mcpu=tms34010 -show-encoding %s | FileCheck %s --check-prefix=ENC
; RUN: echo e0 01 c0 01 60 09 6f 01 | llvm-mc -triple=tms340 -mcpu=tms34010 -disassemble --hex > %t
; RUN: FileCheck %s --check-prefix=DIS < %t
; RUN: llvm-mc -triple=tms340 -mcpu=tms34010 -show-encoding < %t | FileCheck %s --check-prefix=ENC

; RUN: llvm-mc -triple=tms340 -mcpu=tms34020 -show-encoding %s | FileCheck %s --check-prefix=ENC
; RUN: echo e0 01 c0 01 60 09 6f 01 | llvm-mc -triple=tms340 -mcpu=tms34020 -disassemble --hex > %t
; RUN: FileCheck %s --check-prefix=DIS < %t
; RUN: llvm-mc -triple=tms340 -mcpu=tms34020 -show-encoding < %t | FileCheck %s --check-prefix=ENC

; TI PUSHST and POPST are single-word instructions, 0x01e0 and 0x01c0.

; ENC:      PUSHST{{.*}}encoding: [0xe0,0x01]
; ENC-NEXT: POPST{{.*}}encoding: [0xc0,0x01]
; ENC-NEXT: RETS 0{{.*}}encoding: [0x60,0x09]
; ENC-NEXT: JUMP SP{{.*}}encoding: [0x6f,0x01]

; DIS:      PUSHST{{$}}
; DIS-NEXT: POPST{{$}}
; DIS-NEXT: RETS 0{{$}}
; DIS-NEXT: JUMP SP{{$}}

        pushst
        POPST
        RETS
        JUMP SP
