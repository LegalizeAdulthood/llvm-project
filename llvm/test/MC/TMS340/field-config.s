; RUN: llvm-mc -triple=tms340 -mcpu=tms34010 -show-encoding %s | FileCheck %s --check-prefix=ENC
; RUN: echo 41 05 7f 07 40 05 60 07 01 d5 1e d7 0f d7 | llvm-mc -triple=tms340 -mcpu=tms34010 -disassemble --hex > %t
; RUN: FileCheck %s --check-prefix=DIS < %t
; RUN: llvm-mc -triple=tms340 -mcpu=tms34010 -show-encoding < %t | FileCheck %s --check-prefix=ENC
; RUN: llvm-mc -triple=tms340 -mcpu=tms34010 -show-inst %s | FileCheck %s --check-prefix=MC
; RUN: echo 41 05 7f 07 40 05 60 07 01 d5 1e d7 0f d7 | llvm-mc -triple=tms340 -mcpu=tms34010 -disassemble --hex -show-inst | FileCheck %s --check-prefix=MC

; RUN: llvm-mc -triple=tms340 -mcpu=tms34020 -show-encoding %s | FileCheck %s --check-prefix=ENC
; RUN: echo 41 05 7f 07 40 05 60 07 01 d5 1e d7 0f d7 | llvm-mc -triple=tms340 -mcpu=tms34020 -disassemble --hex > %t
; RUN: FileCheck %s --check-prefix=DIS < %t
; RUN: llvm-mc -triple=tms340 -mcpu=tms34020 -show-encoding < %t | FileCheck %s --check-prefix=ENC
; RUN: llvm-mc -triple=tms340 -mcpu=tms34020 -show-inst %s | FileCheck %s --check-prefix=MC
; RUN: echo 41 05 7f 07 40 05 60 07 01 d5 1e d7 0f d7 | llvm-mc -triple=tms340 -mcpu=tms34020 -disassemble --hex -show-inst | FileCheck %s --check-prefix=MC

; TI TMS34010 User's Guide, pp. 12-78 and 12-237, and
; TMS34020 User's Guide, pp. 13-111 and 13-230.

; ENC:      SETF 1, 0, 0{{.*}}encoding: [0x41,0x05]
; ENC-NEXT: SETF 31, 1, 1{{.*}}encoding: [0x7f,0x07]
; ENC-NEXT: SETF 32, 0, 0{{.*}}encoding: [0x40,0x05]
; ENC-NEXT: SETF 32, 1, 1{{.*}}encoding: [0x60,0x07]
; ENC-NEXT: EXGF A1, 0{{.*}}encoding: [0x01,0xd5]
; ENC-NEXT: EXGF B14, 1{{.*}}encoding: [0x1e,0xd7]
; ENC-NEXT: EXGF SP, 1{{.*}}encoding: [0x0f,0xd7]

; DIS:      SETF 1, 0, 0{{$}}
; DIS-NEXT: SETF 31, 1, 1{{$}}
; DIS-NEXT: SETF 32, 0, 0{{$}}
; DIS-NEXT: SETF 32, 1, 1{{$}}
; DIS-NEXT: EXGF A1, 0{{$}}
; DIS-NEXT: EXGF B14, 1{{$}}
; DIS-NEXT: EXGF SP, 1{{$}}

; MC:      SETF 32, 1, 1{{.*}}<MCInst #{{[0-9]+}} SETF
; MC-NEXT: <MCOperand Imm:32>
; MC-NEXT: <MCOperand Imm:1>
; MC-NEXT: <MCOperand Imm:1>>
; MC:      EXGF B14, 1{{.*}}<MCInst #{{[0-9]+}} EXGF
; MC-NEXT: <MCOperand Reg:B14>
; MC-NEXT: <MCOperand Reg:B14>
; MC-NEXT: <MCOperand Imm:1>>

        SETF 1, 0
        SETF 31, 1, 1
        SETF 32, 0, 0
        setf (16+16), 1, 1
        EXGF A1
        EXGF B14, 1
        EXGF A15, 1
