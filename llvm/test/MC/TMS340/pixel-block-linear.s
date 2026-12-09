; RUN: llvm-mc -triple=tms340 -mcpu=tms34010 -show-encoding %s | FileCheck %s --check-prefix=ENC
; RUN: echo 00 0f 20 0f c0 0f | llvm-mc -triple=tms340 -mcpu=tms34010 -disassemble --hex > %t
; RUN: FileCheck %s --check-prefix=DIS < %t
; RUN: llvm-mc -triple=tms340 -mcpu=tms34010 -show-encoding < %t | FileCheck %s --check-prefix=ENC

; RUN: llvm-mc -triple=tms340 -mcpu=tms34020 -show-encoding %s | FileCheck %s --check-prefix=ENC
; RUN: echo 00 0f 20 0f c0 0f | llvm-mc -triple=tms340 -mcpu=tms34020 -disassemble --hex > %t
; RUN: FileCheck %s --check-prefix=DIS < %t
; RUN: llvm-mc -triple=tms340 -mcpu=tms34020 -show-encoding < %t | FileCheck %s --check-prefix=ENC

; ENC:      PIXBLT L, L{{.*}}encoding: [0x00,0x0f]
; ENC-NEXT: PIXBLT L, XY{{.*}}encoding: [0x20,0x0f]
; ENC-NEXT: FILL L{{.*}}encoding: [0xc0,0x0f]

; DIS:      PIXBLT L, L{{$}}
; DIS-NEXT: PIXBLT L, XY{{$}}
; DIS-NEXT: FILL L{{$}}

        pixblt l,l
        PIXBLT L,xY
        FILL L
