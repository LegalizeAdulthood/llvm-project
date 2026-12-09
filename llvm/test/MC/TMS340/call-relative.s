; RUN: llvm-mc -triple=tms340 -mcpu=tms34010 -show-encoding %s | FileCheck %s --check-prefix=ENC
; RUN: echo 3f 0d fe ff 3f 0d 00 00 3f 0d ff 7f 3f 0d 00 80 5f 0d 00 00 00 00 | llvm-mc -triple=tms340 -mcpu=tms34010 -disassemble --hex > %t
; RUN: FileCheck %s --check-prefix=DIS < %t
; RUN: llvm-mc -triple=tms340 -mcpu=tms34010 -show-encoding < %t | FileCheck %s --check-prefix=ENC

; RUN: llvm-mc -triple=tms340 -mcpu=tms34020 -show-encoding %s | FileCheck %s --check-prefix=ENC
; RUN: echo 3f 0d fe ff 3f 0d 00 00 3f 0d ff 7f 3f 0d 00 80 5f 0d 00 00 00 00 | llvm-mc -triple=tms340 -mcpu=tms34020 -disassemble --hex > %t
; RUN: FileCheck %s --check-prefix=DIS < %t
; RUN: llvm-mc -triple=tms340 -mcpu=tms34020 -show-encoding < %t | FileCheck %s --check-prefix=ENC

; TI CALLR: 0x0d3f followed by one signed word displacement.

; ENC:      CALLR ${{.*}}encoding: [0x3f,0x0d,0xfe,0xff]
; ENC-NEXT: CALLR $+32{{.*}}encoding: [0x3f,0x0d,0x00,0x00]
; ENC-NEXT: CALLR $+524304{{.*}}encoding: [0x3f,0x0d,0xff,0x7f]
; ENC-NEXT: CALLR $-524256{{.*}}encoding: [0x3f,0x0d,0x00,0x80]
; ENC-NEXT: CALLA 0{{.*}}encoding: [0x5f,0x0d,0x00,0x00,0x00,0x00]

; DIS:      CALLR ${{$}}
; DIS-NEXT: CALLR $+32{{$}}
; DIS-NEXT: CALLR $+524304{{$}}
; DIS-NEXT: CALLR $-524256{{$}}
; DIS-NEXT: CALLA 0{{$}}

        CALLR $
        CALLR $+32
        callr $+524304
        CALLR $-524256
        CALLA 0
