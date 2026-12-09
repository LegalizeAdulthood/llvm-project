; RUN: llvm-mc -triple=tms340 -mcpu=tms34010 -show-encoding %s | FileCheck %s --check-prefix=ENC
; RUN: echo c0 0f e0 0f 00 03 | llvm-mc -triple=tms340 -mcpu=tms34010 -disassemble --hex > %t
; RUN: FileCheck %s --check-prefix=DIS < %t
; RUN: llvm-mc -triple=tms340 -mcpu=tms34010 -show-encoding < %t | FileCheck %s --check-prefix=ENC

; RUN: llvm-mc -triple=tms340 -mcpu=tms34020 -show-encoding %s | FileCheck %s --check-prefix=ENC
; RUN: echo c0 0f e0 0f 00 03 | llvm-mc -triple=tms340 -mcpu=tms34020 -disassemble --hex > %t
; RUN: FileCheck %s --check-prefix=DIS < %t
; RUN: llvm-mc -triple=tms340 -mcpu=tms34020 -show-encoding < %t | FileCheck %s --check-prefix=ENC

; ENC:      FILL L{{.*}}encoding: [0xc0,0x0f]
; ENC-NEXT: FILL XY{{.*}}encoding: [0xe0,0x0f]
; ENC-NEXT: NOP{{.*}}encoding: [0x00,0x03]

; DIS:      FILL L{{$}}
; DIS-NEXT: FILL XY{{$}}
; DIS-NEXT: NOP{{$}}

        fill l
        FILL xY
        NOP
