; RUN: llvm-mc -triple=tms340 -mcpu=tms34020 -show-encoding %s | FileCheck %s --check-prefix=ENC
; RUN: echo 60 06 00 00 00 40 63 06 97 56 34 b2 7f 06 8f ff ff ff 74 06 82 ff 00 00 61 06 00 02 00 00 60 06 01 00 00 40 | llvm-mc -triple=tms340 -mcpu=tms34020 -disassemble --hex > %t
; RUN: FileCheck %s --check-prefix=DIS < %t
; RUN: llvm-mc -triple=tms340 -mcpu=tms34020 -show-encoding < %t | FileCheck %s --check-prefix=ENC
; RUN: echo CMOVCG A0, 0 | not llvm-mc -triple=tms340 -mcpu=tms34010 2>&1 | FileCheck %s --check-prefix=CPU
; RUN: echo 61 06 00 03 | llvm-mc -triple=tms340 -mcpu=tms34010 -disassemble --hex 2>&1 | FileCheck %s --check-prefix=BAD
; RUN: echo 61 06 01 00 00 00 | llvm-mc -triple=tms340 -mcpu=tms34020 -disassemble --hex 2>&1 | FileCheck %s --check-prefix=BAD

; CPU: error: instruction requires: TMS34020
; BAD-NOT: CMOVCG
; BAD: warning: invalid instruction encoding
; BAD-NOT: CMOVCG

; ENC:      CMOVCG A0, 0, 2{{.*}}encoding: [0x60,0x06,0x00,0x00,0x00,0x40]
; ENC-NEXT: CMOVCG A3, B7, 1, 1193046, 5{{.*}}encoding: [0x63,0x06,0x97,0x56,0x34,0xb2]
; ENC-NEXT: CMOVCG B15, SP, 1, 2097151, 7{{.*}}encoding: [0x7f,0x06,0x8f,0xff,0xff,0xff]
; ENC-NEXT: CMOVCG B4, A2, 1, 255, 0{{.*}}encoding: [0x74,0x06,0x82,0xff,0x00,0x00]
; ENC-NEXT: CMOVCG A1, 2, 0{{.*}}encoding: [0x61,0x06,0x00,0x02,0x00,0x00]
; ENC-NEXT: CMOVCS 0, 2{{.*}}encoding: [0x60,0x06,0x01,0x00,0x00,0x40]

; DIS:      CMOVCG A0, 0, 2{{$}}
; DIS-NEXT: CMOVCG A3, B7, 1, 1193046, 5{{$}}
; DIS-NEXT: CMOVCG B15, SP, 1, 2097151, 7{{$}}
; DIS-NEXT: CMOVCG B4, A2, 1, 255, 0{{$}}
; DIS-NEXT: CMOVCG A1, 2, 0{{$}}
; DIS-NEXT: CMOVCS 0, 2{{$}}

        cmovcg A0,0,2
        CMOVCG A3,B7,1,0x123456,5
        CMOVCG B15,A15,0x1fffff,7
        CMOVCG B4,A2,255
        CMOVCG A1,B7,0,2
        CMOVCS 0,2
