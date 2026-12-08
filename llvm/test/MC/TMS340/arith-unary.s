; RUN: llvm-mc -triple=tms340 -mcpu=tms34010 -show-encoding %s | FileCheck %s --check-prefix=ENC
; RUN: echo 80 03 9e 03 8f 03 ae 03 b0 03 bf 03 c1 03 dd 03 cf 03 df 03 \
; RUN:   | llvm-mc -triple=tms340 -mcpu=tms34010 -disassemble --hex > %t
; RUN: FileCheck %s --check-prefix=DIS < %t
; RUN: llvm-mc -triple=tms340 -mcpu=tms34010 -show-encoding < %t | FileCheck %s --check-prefix=ENC

; RUN: llvm-mc -triple=tms340 -mcpu=tms34020 -show-encoding %s | FileCheck %s --check-prefix=ENC
; RUN: echo 80 03 9e 03 8f 03 ae 03 b0 03 bf 03 c1 03 dd 03 cf 03 df 03 \
; RUN:   | llvm-mc -triple=tms340 -mcpu=tms34020 -disassemble --hex > %t
; RUN: FileCheck %s --check-prefix=DIS < %t
; RUN: llvm-mc -triple=tms340 -mcpu=tms34020 -show-encoding < %t | FileCheck %s --check-prefix=ENC

; RUN: llvm-mc -triple=tms340 -show-inst %s | FileCheck %s --check-prefix=MC
; RUN: echo 80 03 ae 03 c1 03 | llvm-mc -triple=tms340 -disassemble --hex \
; RUN:   -show-inst | FileCheck %s --check-prefix=MC

; MC:      <MCInst #{{[0-9]+}} ABS
; MC-NEXT: <MCOperand Reg:A0>
; MC-NEXT: <MCOperand Reg:A0>>
; MC:      <MCInst #{{[0-9]+}} NEG
; MC-NEXT: <MCOperand Reg:A14>
; MC-NEXT: <MCOperand Reg:A14>>
; MC:      <MCInst #{{[0-9]+}} NEGB
; MC-NEXT: <MCOperand Reg:A1>
; MC-NEXT: <MCOperand Reg:A1>>

; TI TMS34010 User's Guide, pp. 12-35, 12-168, and 12-169.
; TI TMS34020 User's Guide, pp. 13-32, 13-178, and 13-179.
; The opcode base words are 0380h (ABS), 03A0h (NEG), and 03C0h (NEGB).
; The low five bits encode the register file and register number.

; ENC:      ABS A0{{.*}}encoding: [0x80,0x03]
; ENC-NEXT: ABS B14{{.*}}encoding: [0x9e,0x03]
; ENC-NEXT: ABS SP{{.*}}encoding: [0x8f,0x03]
; ENC-NEXT: NEG A14{{.*}}encoding: [0xae,0x03]
; ENC-NEXT: NEG B0{{.*}}encoding: [0xb0,0x03]
; ENC-NEXT: NEG B15{{.*}}encoding: [0xbf,0x03]
; ENC-NEXT: NEGB A1{{.*}}encoding: [0xc1,0x03]
; ENC-NEXT: NEGB B13{{.*}}encoding: [0xdd,0x03]
; ENC-NEXT: NEGB SP{{.*}}encoding: [0xcf,0x03]
; ENC-NEXT: NEGB B15{{.*}}encoding: [0xdf,0x03]

; DIS:      ABS A0{{$}}
; DIS-NEXT: ABS B14{{$}}
; DIS-NEXT: ABS SP{{$}}
; DIS-NEXT: NEG A14{{$}}
; DIS-NEXT: NEG B0{{$}}
; DIS-NEXT: NEG B15{{$}}
; DIS-NEXT: NEGB A1{{$}}
; DIS-NEXT: NEGB B13{{$}}
; DIS-NEXT: NEGB SP{{$}}
; DIS-NEXT: NEGB B15{{$}}

        ABS A0
        abs b14
        ABS A15
        NEG A14
        NEG B0
        NEG B15
        NEGB A1
        NEGB B13
        NEGB SP
        NEGB B15
