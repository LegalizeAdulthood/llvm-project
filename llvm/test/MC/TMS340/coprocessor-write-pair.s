; RUN: llvm-mc -triple=tms340 -mcpu=tms34020 -show-encoding %s | FileCheck %s --check-prefix=ENC
; RUN: echo 40 06 13 56 34 52 5f 06 8f ff ff ff 54 06 82 ff 00 00 | llvm-mc -triple=tms340 -mcpu=tms34020 -disassemble --hex > %t
; RUN: FileCheck %s --check-prefix=DIS < %t
; RUN: llvm-mc -triple=tms340 -mcpu=tms34020 -show-encoding < %t | FileCheck %s --check-prefix=ENC
; RUN: echo CMOVGC A0, B3, 0, 0 | not llvm-mc -triple=tms340 -mcpu=tms34010 2>&1 | FileCheck %s --check-prefix=CPU
; RUN: echo 40 06 00 03 | llvm-mc -triple=tms340 -mcpu=tms34010 -disassemble --hex 2>&1 | FileCheck %s --check-prefix=BAD
; RUN: echo 40 06 20 00 00 00 | llvm-mc -triple=tms340 -mcpu=tms34020 -disassemble --hex 2>&1 | FileCheck %s --check-prefix=BAD

; CPU: error: instruction requires: TMS34020
; BAD-NOT: CMOVGC
; BAD: warning: invalid instruction encoding
; BAD-NOT: CMOVGC

; ENC:      CMOVGC A0, B3, 0, 1193046, 2{{.*}}encoding: [0x40,0x06,0x13,0x56,0x34,0x52]
; ENC-NEXT: CMOVGC B15, SP, 1, 2097151, 7{{.*}}encoding: [0x5f,0x06,0x8f,0xff,0xff,0xff]
; ENC-NEXT: CMOVGC B4, A2, 1, 255, 0{{.*}}encoding: [0x54,0x06,0x82,0xff,0x00,0x00]

; DIS:      CMOVGC A0, B3, 0, 1193046, 2{{$}}
; DIS-NEXT: CMOVGC B15, SP, 1, 2097151, 7{{$}}
; DIS-NEXT: CMOVGC B4, A2, 1, 255, 0{{$}}

        cmovgc A0,B3,0,0x123456,2
        CMOVGC B15,A15,1,0x1fffff,7
        CMOVGC B4,A2,1,255
