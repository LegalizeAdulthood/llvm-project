; RUN: llvm-mc -triple=tms340 -mcpu=tms34010 -show-encoding %s | FileCheck %s --check-prefix=ENC
; RUN: echo 00 09 01 09 02 09 03 09 04 09 05 09 06 09 07 09 08 09 09 09 0a 09 0b 09 0c 09 0d 09 0e 09 0f 09 10 09 11 09 12 09 13 09 14 09 15 09 16 09 17 09 18 09 19 09 1a 09 1b 09 1c 09 1d 09 1e 09 1f 09 | llvm-mc -triple=tms340 -mcpu=tms34010 -disassemble --hex > %t
; RUN: FileCheck %s --check-prefix=DIS < %t
; RUN: llvm-mc -triple=tms340 -mcpu=tms34010 -show-encoding < %t | FileCheck %s --check-prefix=ENC
; RUN: llvm-mc -triple=tms340 -mcpu=tms34010 -show-inst %s | FileCheck %s --check-prefix=MC
; RUN: echo 00 09 01 09 02 09 03 09 04 09 05 09 06 09 07 09 08 09 09 09 0a 09 0b 09 0c 09 0d 09 0e 09 0f 09 10 09 11 09 12 09 13 09 14 09 15 09 16 09 17 09 18 09 19 09 1a 09 1b 09 1c 09 1d 09 1e 09 1f 09 | llvm-mc -triple=tms340 -mcpu=tms34010 -disassemble --hex -show-inst | FileCheck %s --check-prefix=MC

; RUN: llvm-mc -triple=tms340 -mcpu=tms34020 -show-encoding %s | FileCheck %s --check-prefix=ENC
; RUN: echo 00 09 01 09 02 09 03 09 04 09 05 09 06 09 07 09 08 09 09 09 0a 09 0b 09 0c 09 0d 09 0e 09 0f 09 10 09 11 09 12 09 13 09 14 09 15 09 16 09 17 09 18 09 19 09 1a 09 1b 09 1c 09 1d 09 1e 09 1f 09 | llvm-mc -triple=tms340 -mcpu=tms34020 -disassemble --hex > %t
; RUN: FileCheck %s --check-prefix=DIS < %t
; RUN: llvm-mc -triple=tms340 -mcpu=tms34020 -show-encoding < %t | FileCheck %s --check-prefix=ENC
; RUN: llvm-mc -triple=tms340 -mcpu=tms34020 -show-inst %s | FileCheck %s --check-prefix=MC
; RUN: echo 00 09 01 09 02 09 03 09 04 09 05 09 06 09 07 09 08 09 09 09 0a 09 0b 09 0c 09 0d 09 0e 09 0f 09 10 09 11 09 12 09 13 09 14 09 15 09 16 09 17 09 18 09 19 09 1a 09 1b 09 1c 09 1d 09 1e 09 1f 09 | llvm-mc -triple=tms340 -mcpu=tms34020 -disassemble --hex -show-inst | FileCheck %s --check-prefix=MC

; TI TRAP: 00001001000 NNNNN.

; ENC:      TRAP 0{{.*}}encoding: [0x00,0x09]
; ENC-NEXT: TRAP 1{{.*}}encoding: [0x01,0x09]
; ENC-NEXT: TRAP 2{{.*}}encoding: [0x02,0x09]
; ENC-NEXT: TRAP 3{{.*}}encoding: [0x03,0x09]
; ENC-NEXT: TRAP 4{{.*}}encoding: [0x04,0x09]
; ENC-NEXT: TRAP 5{{.*}}encoding: [0x05,0x09]
; ENC-NEXT: TRAP 6{{.*}}encoding: [0x06,0x09]
; ENC-NEXT: TRAP 7{{.*}}encoding: [0x07,0x09]
; ENC-NEXT: TRAP 8{{.*}}encoding: [0x08,0x09]
; ENC-NEXT: TRAP 9{{.*}}encoding: [0x09,0x09]
; ENC-NEXT: TRAP 10{{.*}}encoding: [0x0a,0x09]
; ENC-NEXT: TRAP 11{{.*}}encoding: [0x0b,0x09]
; ENC-NEXT: TRAP 12{{.*}}encoding: [0x0c,0x09]
; ENC-NEXT: TRAP 13{{.*}}encoding: [0x0d,0x09]
; ENC-NEXT: TRAP 14{{.*}}encoding: [0x0e,0x09]
; ENC-NEXT: TRAP 15{{.*}}encoding: [0x0f,0x09]
; ENC-NEXT: TRAP 16{{.*}}encoding: [0x10,0x09]
; ENC-NEXT: TRAP 17{{.*}}encoding: [0x11,0x09]
; ENC-NEXT: TRAP 18{{.*}}encoding: [0x12,0x09]
; ENC-NEXT: TRAP 19{{.*}}encoding: [0x13,0x09]
; ENC-NEXT: TRAP 20{{.*}}encoding: [0x14,0x09]
; ENC-NEXT: TRAP 21{{.*}}encoding: [0x15,0x09]
; ENC-NEXT: TRAP 22{{.*}}encoding: [0x16,0x09]
; ENC-NEXT: TRAP 23{{.*}}encoding: [0x17,0x09]
; ENC-NEXT: TRAP 24{{.*}}encoding: [0x18,0x09]
; ENC-NEXT: TRAP 25{{.*}}encoding: [0x19,0x09]
; ENC-NEXT: TRAP 26{{.*}}encoding: [0x1a,0x09]
; ENC-NEXT: TRAP 27{{.*}}encoding: [0x1b,0x09]
; ENC-NEXT: TRAP 28{{.*}}encoding: [0x1c,0x09]
; ENC-NEXT: TRAP 29{{.*}}encoding: [0x1d,0x09]
; ENC-NEXT: TRAP 30{{.*}}encoding: [0x1e,0x09]
; ENC-NEXT: TRAP 31{{.*}}encoding: [0x1f,0x09]

; DIS:      TRAP 0{{$}}
; DIS-NEXT: TRAP 1{{$}}
; DIS-NEXT: TRAP 2{{$}}
; DIS-NEXT: TRAP 3{{$}}
; DIS-NEXT: TRAP 4{{$}}
; DIS-NEXT: TRAP 5{{$}}
; DIS-NEXT: TRAP 6{{$}}
; DIS-NEXT: TRAP 7{{$}}
; DIS-NEXT: TRAP 8{{$}}
; DIS-NEXT: TRAP 9{{$}}
; DIS-NEXT: TRAP 10{{$}}
; DIS-NEXT: TRAP 11{{$}}
; DIS-NEXT: TRAP 12{{$}}
; DIS-NEXT: TRAP 13{{$}}
; DIS-NEXT: TRAP 14{{$}}
; DIS-NEXT: TRAP 15{{$}}
; DIS-NEXT: TRAP 16{{$}}
; DIS-NEXT: TRAP 17{{$}}
; DIS-NEXT: TRAP 18{{$}}
; DIS-NEXT: TRAP 19{{$}}
; DIS-NEXT: TRAP 20{{$}}
; DIS-NEXT: TRAP 21{{$}}
; DIS-NEXT: TRAP 22{{$}}
; DIS-NEXT: TRAP 23{{$}}
; DIS-NEXT: TRAP 24{{$}}
; DIS-NEXT: TRAP 25{{$}}
; DIS-NEXT: TRAP 26{{$}}
; DIS-NEXT: TRAP 27{{$}}
; DIS-NEXT: TRAP 28{{$}}
; DIS-NEXT: TRAP 29{{$}}
; DIS-NEXT: TRAP 30{{$}}
; DIS-NEXT: TRAP 31{{$}}

; MC: TRAP 0{{.*}}<MCInst #{{[0-9]+}} TRAP0>
; MC: TRAP 31{{.*}}<MCInst #{{[0-9]+}} TRAP
; MC-NEXT: <MCOperand Imm:31>>

        TRAP 0
        TRAP 1
        TRAP 2
        TRAP 3
        TRAP 4
        trap (4+1)
        TRAP 6
        TRAP 7
        TRAP 8
        TRAP 9
        TRAP 10
        TRAP 11
        TRAP 12
        TRAP 13
        TRAP 14
        TRAP 15
        TRAP 16
        TRAP 17
        TRAP 18
        TRAP 19
        TRAP 20
        TRAP 21
        TRAP 22
        TRAP 23
        TRAP 24
        TRAP 25
        TRAP 26
        TRAP 27
        TRAP 28
        TRAP 29
        TRAP 30
        TRAP 31
