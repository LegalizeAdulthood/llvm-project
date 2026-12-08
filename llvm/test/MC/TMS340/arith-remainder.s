; RUN: llvm-mc -triple=tms340 -mcpu=tms34010 -show-encoding -verify %s | FileCheck %s --check-prefix=ENC
; RUN: echo 22 6c bc 6d 85 6c 95 6c 0e 6c f1 6d 62 6e d4 6e c7 6e 19 6f 1e 6e 3f 6e 2f 6e \
; RUN:   | llvm-mc -triple=tms340 -mcpu=tms34010 -disassemble --hex > %t
; RUN: FileCheck %s --check-prefix=DIS < %t
; RUN: llvm-mc -triple=tms340 -mcpu=tms34010 -show-encoding < %t | FileCheck %s --check-prefix=ENC

; RUN: llvm-mc -triple=tms340 -mcpu=tms34020 -show-encoding -verify %s | FileCheck %s --check-prefix=ENC
; RUN: echo 22 6c bc 6d 85 6c 95 6c 0e 6c f1 6d 62 6e d4 6e c7 6e 19 6f 1e 6e 3f 6e 2f 6e \
; RUN:   | llvm-mc -triple=tms340 -mcpu=tms34020 -disassemble --hex > %t
; RUN: FileCheck %s --check-prefix=DIS < %t
; RUN: llvm-mc -triple=tms340 -mcpu=tms34020 -show-encoding < %t | FileCheck %s --check-prefix=ENC

; RUN: llvm-mc -triple=tms340 -show-inst -verify %s | FileCheck %s --check-prefix=MC
; RUN: echo 22 6c 19 6f | llvm-mc -triple=tms340 -disassemble --hex \
; RUN:   -show-inst | FileCheck %s --check-prefix=MC

; MC:      MODS A1, A2{{.*}}<MCInst #{{[0-9]+}} MODSrr
; MC-NEXT: <MCOperand Reg:A2>
; MC-NEXT: <MCOperand Reg:A2>
; MC-NEXT: <MCOperand Reg:A1>>
; MC:      MODU B8, B9{{.*}}<MCInst #{{[0-9]+}} MODUrr
; MC-NEXT: <MCOperand Reg:B9>
; MC-NEXT: <MCOperand Reg:B9>
; MC-NEXT: <MCOperand Reg:B8>>

; TI TMS34010 User's Guide, pp. 12-113 and 12-114, and TMS34020
; User's Guide, pp. 13-152 and 13-153. The opcode words start at
; 6C00h (MODS) or 6E00h (MODU), with low bits SSSS R DDDD.
; Both even and odd destinations use a single register, including register 14.

; ENC:      MODS A1, A2{{.*}}encoding: [0x22,0x6c]
; ENC-NEXT: MODS B13, B12{{.*}}encoding: [0xbc,0x6d]
; ENC-NEXT: MODS A4, A5{{.*}}encoding: [0x85,0x6c]
; ENC-NEXT: MODS B4, B5{{.*}}encoding: [0x95,0x6c]
; ENC-NEXT: MODS A0, A14{{.*}}encoding: [0x0e,0x6c]
; ENC-NEXT: MODS B15, B1{{.*}}encoding: [0xf1,0x6d]
; ENC-NEXT: MODU A3, A2{{.*}}encoding: [0x62,0x6e]
; ENC-NEXT: MODU B6, B4{{.*}}encoding: [0xd4,0x6e]
; ENC-NEXT: MODU A6, A7{{.*}}encoding: [0xc7,0x6e]
; ENC-NEXT: MODU B8, B9{{.*}}encoding: [0x19,0x6f]
; ENC-NEXT: MODU B0, B14{{.*}}encoding: [0x1e,0x6e]
; ENC-NEXT: MODU B1, B15{{.*}}encoding: [0x3f,0x6e]
; ENC-NEXT: MODU A1, SP{{.*}}encoding: [0x2f,0x6e]

; DIS:      MODS A1, A2{{$}}
; DIS-NEXT: MODS B13, B12{{$}}
; DIS-NEXT: MODS A4, A5{{$}}
; DIS-NEXT: MODS B4, B5{{$}}
; DIS-NEXT: MODS A0, A14{{$}}
; DIS-NEXT: MODS B15, B1{{$}}
; DIS-NEXT: MODU A3, A2{{$}}
; DIS-NEXT: MODU B6, B4{{$}}
; DIS-NEXT: MODU A6, A7{{$}}
; DIS-NEXT: MODU B8, B9{{$}}
; DIS-NEXT: MODU B0, B14{{$}}
; DIS-NEXT: MODU B1, B15{{$}}
; DIS-NEXT: MODU A1, SP{{$}}

        MODS A1, A2
        MODS B13, B12
        mods a4, a5
        MODS B4, B5
        MODS A0, A14
        MODS SP, B1
        MODU A3, A2
        MODU B6, B4
        MODU A6, A7
        MODU B8, B9
        MODU B0, B14
        MODU B1, SP
        MODU A1, A15
