; RUN: llvm-mc -triple=tms340 -mcpu=tms34020 -show-encoding %s | FileCheck %s --check-prefix=ENC
; RUN: echo a0 06 01 00 00 40 b3 06 00 56 34 b2 b7 06 80 56 34 12 df 06 9e ff ff ff cf 06 1f ff 00 00 | llvm-mc -triple=tms340 -mcpu=tms34020 -disassemble --hex > %t
; RUN: FileCheck %s --check-prefix=DIS < %t
; RUN: llvm-mc -triple=tms340 -mcpu=tms34020 -show-encoding < %t | FileCheck %s --check-prefix=ENC
; RUN: echo CMOVCM *A0+, 1, 0, 0 | not llvm-mc -triple=tms340 -mcpu=tms34010 2>&1 | FileCheck %s --check-prefix=CPU
; RUN: echo a0 06 00 03 | llvm-mc -triple=tms340 -mcpu=tms34010 -disassemble --hex 2>&1 | FileCheck %s --check-prefix=BAD
; RUN: echo a0 06 81 00 00 00 | llvm-mc -triple=tms340 -mcpu=tms34020 -disassemble --hex 2>&1 | FileCheck %s --check-prefix=BAD

; CPU: error: instruction requires: TMS34020
; BAD-NOT: CMOVCM
; BAD: warning: invalid instruction encoding
; BAD-NOT: CMOVCM

; ENC:      CMOVCM *A0+, 1, 0, 0, 2{{.*}}encoding: [0xa0,0x06,0x01,0x00,0x00,0x40]
; ENC-NEXT: CMOVCM *B3+, 32, 0, 1193046, 5{{.*}}encoding: [0xb3,0x06,0x00,0x56,0x34,0xb2]
; ENC-NEXT: CMOVCM *B7+, 16, 1, 1193046, 0{{.*}}encoding: [0xb7,0x06,0x80,0x56,0x34,0x12]
; ENC-NEXT: CMOVCM -*B15, 15, 1, 2097151, 7{{.*}}encoding: [0xdf,0x06,0x9e,0xff,0xff,0xff]
; ENC-NEXT: CMOVCM -*SP, 31, 0, 255, 0{{.*}}encoding: [0xcf,0x06,0x1f,0xff,0x00,0x00]

; DIS:      CMOVCM *A0+, 1, 0, 0, 2{{$}}
; DIS-NEXT: CMOVCM *B3+, 32, 0, 1193046, 5{{$}}
; DIS-NEXT: CMOVCM *B7+, 16, 1, 1193046, 0{{$}}
; DIS-NEXT: CMOVCM -*B15, 15, 1, 2097151, 7{{$}}
; DIS-NEXT: CMOVCM -*SP, 31, 0, 255, 0{{$}}

        cmovcm *A0+,1,0,0,2
        CMOVCM *B3+,32,0,0x123456,5
        CMOVCM *B7+,16,1,0x123456
        CMOVCM -*B15,15,1,0x1fffff,7
        CMOVCM -*A15,31,0,255
