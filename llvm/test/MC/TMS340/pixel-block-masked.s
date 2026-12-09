; RUN: llvm-mc -triple=tms340 -mcpu=tms34020 -show-encoding %s | FileCheck %s --check-prefix=ENC
; RUN: echo 17 0e 00 0f | llvm-mc -triple=tms340 -mcpu=tms34020 -disassemble --hex > %t
; RUN: FileCheck %s --check-prefix=DIS < %t
; RUN: llvm-mc -triple=tms340 -mcpu=tms34020 -show-encoding < %t | FileCheck %s --check-prefix=ENC
; RUN: echo PIXBLT L, M, L | not llvm-mc -triple=tms340 -mcpu=tms34010 2>&1 | FileCheck %s --check-prefix=CPU
; RUN: echo 17 0e | llvm-mc -triple=tms340 -mcpu=tms34010 -disassemble --hex 2>&1 | FileCheck %s --check-prefix=BAD

; CPU: error: instruction requires: TMS34020
; BAD-NOT: PIXBLT
; BAD: warning: invalid instruction encoding
; BAD-NOT: PIXBLT

; ENC:      PIXBLT L, M, L{{.*}}encoding: [0x17,0x0e]
; ENC-NEXT: PIXBLT L, L{{.*}}encoding: [0x00,0x0f]

; DIS:      PIXBLT L, M, L{{$}}
; DIS-NEXT: PIXBLT L, L{{$}}

        pixblt l,m,L
        PIXBLT L, L
