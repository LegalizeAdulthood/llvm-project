; RUN: llvm-mc -triple=tms340 -mcpu=tms34020 -show-encoding %s | FileCheck %s --check-prefix=ENC
; RUN: echo f7 06 83 56 34 b2 e7 06 13 ff 00 00 ef 06 9f ff ff ff e0 06 00 00 00 00 | llvm-mc -triple=tms340 -mcpu=tms34020 -disassemble --hex > %t
; RUN: FileCheck %s --check-prefix=DIS < %t
; RUN: llvm-mc -triple=tms340 -mcpu=tms34020 -show-encoding < %t | FileCheck %s --check-prefix=ENC
; RUN: echo CMOVMC *A3+, B7, 1, 0 | not llvm-mc -triple=tms340 -mcpu=tms34010 2>&1 | FileCheck %s --check-prefix=CPU
; RUN: echo e0 06 00 03 | llvm-mc -triple=tms340 -mcpu=tms34010 -disassemble --hex 2>&1 | FileCheck %s --check-prefix=BAD
; RUN: echo e0 06 20 00 00 00 | llvm-mc -triple=tms340 -mcpu=tms34020 -disassemble --hex 2>&1 | FileCheck %s --check-prefix=BAD

; CPU: error: instruction requires: TMS34020
; BAD-NOT: CMOVMC
; BAD: warning: invalid instruction encoding
; BAD-NOT: CMOVMC

; ENC:      CMOVMC *A3+, B7, 1, 1193046, 5{{.*}}encoding: [0xf7,0x06,0x83,0x56,0x34,0xb2]
; ENC-NEXT: CMOVMC *B3+, A7, 0, 255, 0{{.*}}encoding: [0xe7,0x06,0x13,0xff,0x00,0x00]
; ENC-NEXT: CMOVMC *B15+, SP, 1, 2097151, 7{{.*}}encoding: [0xef,0x06,0x9f,0xff,0xff,0xff]
; ENC-NEXT: CMOVMC *A0+, A0, 0, 0, 0{{.*}}encoding: [0xe0,0x06,0x00,0x00,0x00,0x00]

; DIS:      CMOVMC *A3+, B7, 1, 1193046, 5{{$}}
; DIS-NEXT: CMOVMC *B3+, A7, 0, 255, 0{{$}}
; DIS-NEXT: CMOVMC *B15+, SP, 1, 2097151, 7{{$}}
; DIS-NEXT: CMOVMC *A0+, A0, 0, 0, 0{{$}}

        cmovmc *A3+,B7,1,0x123456,5
        CMOVMC *B3+,A7,0,255
        CMOVMC *B15+,A15,1,0x1fffff,7
        CMOVMC *A0+,A0,0,0
