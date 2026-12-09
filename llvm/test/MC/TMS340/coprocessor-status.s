; RUN: llvm-mc -triple=tms340 -mcpu=tms34020 -show-encoding %s | FileCheck %s --check-prefix=ENC
; RUN: echo 60 06 01 00 00 00 60 06 01 56 34 f2 60 06 01 ff ff 9f 00 03 | llvm-mc -triple=tms340 -mcpu=tms34020 -disassemble --hex > %t
; RUN: FileCheck %s --check-prefix=DIS < %t
; RUN: llvm-mc -triple=tms340 -mcpu=tms34020 -show-encoding < %t | FileCheck %s --check-prefix=ENC
; RUN: echo CMOVCS 0 | not llvm-mc -triple=tms340 -mcpu=tms34010 2>&1 | FileCheck %s --check-prefix=CPU
; RUN: echo 60 06 00 03 | llvm-mc -triple=tms340 -mcpu=tms34010 -disassemble --hex 2>&1 | FileCheck %s --check-prefix=BAD

; CPU: error: instruction requires: TMS34020
; BAD-NOT: CMOVCS
; BAD: warning: invalid instruction encoding
; BAD: NOP

; ENC:      CMOVCS 0, 0{{.*}}encoding: [0x60,0x06,0x01,0x00,0x00,0x00]
; ENC-NEXT: CMOVCS 1193046, 7{{.*}}encoding: [0x60,0x06,0x01,0x56,0x34,0xf2]
; ENC-NEXT: CMOVCS 2097151, 4{{.*}}encoding: [0x60,0x06,0x01,0xff,0xff,0x9f]
; ENC-NEXT: NOP{{.*}}encoding: [0x00,0x03]

; DIS:      CMOVCS 0, 0{{$}}
; DIS-NEXT: CMOVCS 1193046, 7{{$}}
; DIS-NEXT: CMOVCS 2097151, 4{{$}}
; DIS-NEXT: NOP{{$}}

        cmovcs 0
        CMOVCS 0x123456,7
        .coproc 4
        CMOVCS 0x1fffff
        NOP
