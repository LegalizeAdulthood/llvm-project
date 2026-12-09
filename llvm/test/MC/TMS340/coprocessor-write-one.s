; RUN: llvm-mc -triple=tms340 -mcpu=tms34020 -show-encoding %s | FileCheck %s --check-prefix=ENC
; RUN: echo 20 06 00 00 00 40 37 06 00 56 34 12 2f 06 00 ff 00 20 3f 06 00 ff ff ff | llvm-mc -triple=tms340 -mcpu=tms34020 -disassemble --hex > %t
; RUN: FileCheck %s --check-prefix=DIS < %t
; RUN: llvm-mc -triple=tms340 -mcpu=tms34020 -show-encoding < %t | FileCheck %s --check-prefix=ENC
; RUN: echo CMOVGC A0, 0 | not llvm-mc -triple=tms340 -mcpu=tms34010 2>&1 | FileCheck %s --check-prefix=CPU
; RUN: echo 20 06 00 03 | llvm-mc -triple=tms340 -mcpu=tms34010 -disassemble --hex 2>&1 | FileCheck %s --check-prefix=BAD
; RUN: echo 20 06 01 00 00 00 | llvm-mc -triple=tms340 -mcpu=tms34020 -disassemble --hex 2>&1 | FileCheck %s --check-prefix=BAD

; CPU: error: instruction requires: TMS34020
; BAD-NOT: CMOVGC
; BAD: warning: invalid instruction encoding
; BAD-NOT: CMOVGC

; ENC:      CMOVGC A0, 0, 2{{.*}}encoding: [0x20,0x06,0x00,0x00,0x00,0x40]
; ENC-NEXT: CMOVGC B7, 1193046, 0{{.*}}encoding: [0x37,0x06,0x00,0x56,0x34,0x12]
; ENC-NEXT: CMOVGC SP, 255, 1{{.*}}encoding: [0x2f,0x06,0x00,0xff,0x00,0x20]
; ENC-NEXT: CMOVGC B15, 2097151, 7{{.*}}encoding: [0x3f,0x06,0x00,0xff,0xff,0xff]

; DIS:      CMOVGC A0, 0, 2{{$}}
; DIS-NEXT: CMOVGC B7, 1193046, 0{{$}}
; DIS-NEXT: CMOVGC SP, 255, 1{{$}}
; DIS-NEXT: CMOVGC B15, 2097151, 7{{$}}

        cmovgc A0,0,2
        CMOVGC B7,0x123456
        CMOVGC A15,255,1
        CMOVGC B15,0x1fffff,7
