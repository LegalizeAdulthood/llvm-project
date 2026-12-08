; RUN: llvm-mc -triple=tms340 -mcpu=tms34010 -show-encoding %s | FileCheck %s --check-prefix=ENC
; RUN: echo 22 90 bc 93 43 94 f7 97 85 98 19 9b ef 9b | llvm-mc -triple=tms340 -mcpu=tms34010 -disassemble --hex > %t
; RUN: FileCheck %s --check-prefix=DIS < %t
; RUN: llvm-mc -triple=tms340 -mcpu=tms34010 -show-encoding < %t | FileCheck %s --check-prefix=ENC
; RUN: llvm-mc -triple=tms340 -mcpu=tms34010 -show-inst %s | FileCheck %s --check-prefix=MC
; RUN: echo 22 90 bc 93 43 94 f7 97 85 98 19 9b ef 9b \
; RUN:   | llvm-mc -triple=tms340 -mcpu=tms34010 -disassemble --hex -show-inst | FileCheck %s --check-prefix=MC

; RUN: llvm-mc -triple=tms340 -mcpu=tms34020 -show-encoding %s | FileCheck %s --check-prefix=ENC
; RUN: echo 22 90 bc 93 43 94 f7 97 85 98 19 9b ef 9b | llvm-mc -triple=tms340 -mcpu=tms34020 -disassemble --hex > %t
; RUN: FileCheck %s --check-prefix=DIS < %t
; RUN: llvm-mc -triple=tms340 -mcpu=tms34020 -show-encoding < %t | FileCheck %s --check-prefix=ENC
; RUN: llvm-mc -triple=tms340 -mcpu=tms34020 -show-inst %s | FileCheck %s --check-prefix=MC
; RUN: echo 22 90 bc 93 43 94 f7 97 85 98 19 9b ef 9b \
; RUN:   | llvm-mc -triple=tms340 -mcpu=tms34020 -disassemble --hex -show-inst | FileCheck %s --check-prefix=MC

; TI TMS34010 User's Guide, pp. 12-128, 12-139 and 12-141, and
; TMS34020 User's Guide, pp. 13-160 and 13-161.

; ENC:      MOVE A1, *A2+, 0{{.*}}encoding: [0x22,0x90]
; ENC-NEXT: MOVE B13, *B12+, 1{{.*}}encoding: [0xbc,0x93]
; ENC-NEXT: MOVE *A2+, A3, 0{{.*}}encoding: [0x43,0x94]
; ENC-NEXT: MOVE *B15+, B7, 1{{.*}}encoding: [0xf7,0x97]
; ENC-NEXT: MOVE *A4+, *A5+, 0{{.*}}encoding: [0x85,0x98]
; ENC-NEXT: MOVE *B8+, *B9+, 1{{.*}}encoding: [0x19,0x9b]
; ENC-NEXT: MOVE *SP+, *SP+, 1{{.*}}encoding: [0xef,0x9b]

; DIS:      MOVE A1, *A2+, 0{{$}}
; DIS-NEXT: MOVE B13, *B12+, 1{{$}}
; DIS-NEXT: MOVE *A2+, A3, 0{{$}}
; DIS-NEXT: MOVE *B15+, B7, 1{{$}}
; DIS-NEXT: MOVE *A4+, *A5+, 0{{$}}
; DIS-NEXT: MOVE *B8+, *B9+, 1{{$}}
; DIS-NEXT: MOVE *SP+, *SP+, 1{{$}}

; The encoded register pair comes first, then the tied address inputs.
; MC:      MOVE A1, *A2+, 0{{.*}}<MCInst #{{[0-9]+}} MOVErmp
; MC-NEXT: <MCOperand Reg:A2>
; MC-NEXT: <MCOperand Reg:A1>
; MC-NEXT: <MCOperand Reg:A2>
; MC-NEXT: <MCOperand Imm:0>>

; MC:      MOVE *B15+, B7, 1{{.*}}<MCInst #{{[0-9]+}} MOVEmpr
; MC-NEXT: <MCOperand Reg:B7>
; MC-NEXT: <MCOperand Reg:B15>
; MC-NEXT: <MCOperand Reg:B15>
; MC-NEXT: <MCOperand Imm:1>>

; MC:      MOVE *B8+, *B9+, 1{{.*}}<MCInst #{{[0-9]+}} MOVEmpmp
; MC-NEXT: <MCOperand Reg:B9>
; MC-NEXT: <MCOperand Reg:B8>
; MC-NEXT: <MCOperand Reg:B9>
; MC-NEXT: <MCOperand Reg:B8>
; MC-NEXT: <MCOperand Imm:1>>

        MOVE A1, *A2+
        move b13, *b12+, 1
        MOVE *A2+, A3, 0
        MOVE *SP+, B7, 1
        MOVE *A4+, *A5+
        MOVE *B8+, *B9+, 1
        MOVE *SP+, *SP+, 1
