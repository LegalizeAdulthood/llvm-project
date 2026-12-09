; RUN: llvm-mc -triple=tms340 -mcpu=tms34010 -show-encoding %s | FileCheck %s --check-prefix=ENC
; RUN: echo 40 0f 60 0f | llvm-mc -triple=tms340 -mcpu=tms34010 -disassemble --hex > %t
; RUN: FileCheck %s --check-prefix=DIS < %t
; RUN: llvm-mc -triple=tms340 -mcpu=tms34010 -show-encoding < %t | FileCheck %s --check-prefix=ENC

; RUN: llvm-mc -triple=tms340 -mcpu=tms34020 -show-encoding %s | FileCheck %s --check-prefix=ENC
; RUN: echo 40 0f 60 0f | llvm-mc -triple=tms340 -mcpu=tms34020 -disassemble --hex > %t
; RUN: FileCheck %s --check-prefix=DIS < %t
; RUN: llvm-mc -triple=tms340 -mcpu=tms34020 -show-encoding < %t | FileCheck %s --check-prefix=ENC

; ENC:      PIXBLT XY, L{{.*}}encoding: [0x40,0x0f]
; ENC-NEXT: PIXBLT XY, XY{{.*}}encoding: [0x60,0x0f]

; DIS:      PIXBLT XY, L{{$}}
; DIS-NEXT: PIXBLT XY, XY{{$}}

        pixblt xY,l
        PIXBLT XY,XY
