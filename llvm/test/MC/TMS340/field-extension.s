; RUN: llvm-mc -triple=tms340 -mcpu=tms34010 -show-encoding %s | FileCheck %s --check-prefix=ENC
; RUN: echo 01 05 1c 07 0f 05 25 05 3f 07 31 05 40 05 | llvm-mc -triple=tms340 -mcpu=tms34010 -disassemble --hex > %t
; RUN: FileCheck %s --check-prefix=DIS < %t
; RUN: llvm-mc -triple=tms340 -mcpu=tms34010 -show-encoding < %t | FileCheck %s --check-prefix=ENC
; RUN: llvm-mc -triple=tms340 -mcpu=tms34010 -show-inst %s | FileCheck %s --check-prefix=MC
; RUN: echo 01 05 1c 07 0f 05 25 05 3f 07 31 05 40 05 | llvm-mc -triple=tms340 -mcpu=tms34010 -disassemble --hex -show-inst | FileCheck %s --check-prefix=MC

; RUN: llvm-mc -triple=tms340 -mcpu=tms34020 -show-encoding %s | FileCheck %s --check-prefix=ENC
; RUN: echo 01 05 1c 07 0f 05 25 05 3f 07 31 05 40 05 | llvm-mc -triple=tms340 -mcpu=tms34020 -disassemble --hex > %t
; RUN: FileCheck %s --check-prefix=DIS < %t
; RUN: llvm-mc -triple=tms340 -mcpu=tms34020 -show-encoding < %t | FileCheck %s --check-prefix=ENC
; RUN: llvm-mc -triple=tms340 -mcpu=tms34020 -show-inst %s | FileCheck %s --check-prefix=MC
; RUN: echo 01 05 1c 07 0f 05 25 05 3f 07 31 05 40 05 | llvm-mc -triple=tms340 -mcpu=tms34020 -disassemble --hex -show-inst | FileCheck %s --check-prefix=MC

; TI TMS34010 User's Guide, pp. 12-238 and 12-257, and
; TMS34020 User's Guide, pp. 13-232 and 13-268.

; ENC:      SEXT A1, 0{{.*}}encoding: [0x01,0x05]
; ENC-NEXT: SEXT B12, 1{{.*}}encoding: [0x1c,0x07]
; ENC-NEXT: SEXT SP, 0{{.*}}encoding: [0x0f,0x05]
; ENC-NEXT: ZEXT A5, 0{{.*}}encoding: [0x25,0x05]
; ENC-NEXT: ZEXT B15, 1{{.*}}encoding: [0x3f,0x07]
; ENC-NEXT: ZEXT B1, 0{{.*}}encoding: [0x31,0x05]
; ENC-NEXT: SETF 32, 0, 0{{.*}}encoding: [0x40,0x05]

; DIS:      SEXT A1, 0{{$}}
; DIS-NEXT: SEXT B12, 1{{$}}
; DIS-NEXT: SEXT SP, 0{{$}}
; DIS-NEXT: ZEXT A5, 0{{$}}
; DIS-NEXT: ZEXT B15, 1{{$}}
; DIS-NEXT: ZEXT B1, 0{{$}}
; DIS-NEXT: SETF 32, 0, 0{{$}}

; MC:      SEXT B12, 1{{.*}}<MCInst #{{[0-9]+}} SEXT
; MC-NEXT: <MCOperand Reg:B12>
; MC-NEXT: <MCOperand Reg:B12>
; MC-NEXT: <MCOperand Imm:1>>
; MC:      ZEXT B15, 1{{.*}}<MCInst #{{[0-9]+}} ZEXT
; MC-NEXT: <MCOperand Reg:B15>
; MC-NEXT: <MCOperand Reg:B15>
; MC-NEXT: <MCOperand Imm:1>>

        SEXT A1
        sext b12, 1
        SEXT A15, 0
        ZEXT A5
        ZEXT B15, 1
        ZEXT B1, 0
        SETF 32, 0
