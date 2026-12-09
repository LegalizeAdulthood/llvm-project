; RUN: llvm-mc -triple=tms340 -mcpu=tms34020 -show-encoding %s | FileCheck %s --check-prefix=ENC
; RUN: echo 81 06 03 00 00 40 80 06 17 56 34 b2 80 06 9f 56 34 12 3e 08 8f ff ff ff 3f 08 12 ff 00 00 | llvm-mc -triple=tms340 -mcpu=tms34020 -disassemble --hex > %t
; RUN: FileCheck %s --check-prefix=DIS < %t
; RUN: llvm-mc -triple=tms340 -mcpu=tms34020 -show-encoding < %t | FileCheck %s --check-prefix=ENC
; RUN: echo CMOVMC *A3+, 1, 0, 0 | not llvm-mc -triple=tms340 -mcpu=tms34010 2>&1 | FileCheck %s --check-prefix=CPU
; RUN: echo 80 06 00 03 | llvm-mc -triple=tms340 -mcpu=tms34010 -disassemble --hex 2>&1 | FileCheck %s --check-prefix=BAD
; RUN: echo 20 08 00 03 | llvm-mc -triple=tms340 -mcpu=tms34010 -disassemble --hex 2>&1 | FileCheck %s --check-prefix=BAD
; RUN: echo 81 06 80 00 00 00 | llvm-mc -triple=tms340 -mcpu=tms34020 -disassemble --hex 2>&1 | FileCheck %s --check-prefix=BAD

; CPU: error: instruction requires: TMS34020
; BAD-NOT: CMOVMC
; BAD: warning: invalid instruction encoding
; BAD-NOT: CMOVMC

; ENC:      CMOVMC *A3+, 1, 0, 0, 2{{.*}}encoding: [0x81,0x06,0x03,0x00,0x00,0x40]
; ENC-NEXT: CMOVMC *B7+, 32, 0, 1193046, 5{{.*}}encoding: [0x80,0x06,0x17,0x56,0x34,0xb2]
; ENC-NEXT: CMOVMC *B15+, 16, 1, 1193046, 0{{.*}}encoding: [0x80,0x06,0x9f,0x56,0x34,0x12]
; ENC-NEXT: CMOVMC -*SP, 15, 1, 2097151, 7{{.*}}encoding: [0x3e,0x08,0x8f,0xff,0xff,0xff]
; ENC-NEXT: CMOVMC -*B2, 31, 0, 255, 0{{.*}}encoding: [0x3f,0x08,0x12,0xff,0x00,0x00]

; DIS:      CMOVMC *A3+, 1, 0, 0, 2{{$}}
; DIS-NEXT: CMOVMC *B7+, 32, 0, 1193046, 5{{$}}
; DIS-NEXT: CMOVMC *B15+, 16, 1, 1193046, 0{{$}}
; DIS-NEXT: CMOVMC -*SP, 15, 1, 2097151, 7{{$}}
; DIS-NEXT: CMOVMC -*B2, 31, 0, 255, 0{{$}}

        cmovmc *A3+,1,0,0,2
        CMOVMC *B7+,32,0,0x123456,5
        CMOVMC *B15+,16,1,0x123456
        CMOVMC -*A15,15,1,0x1fffff,7
        CMOVMC -*B2,31,0,255
