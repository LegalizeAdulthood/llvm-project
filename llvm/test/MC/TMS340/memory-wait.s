; RUN: llvm-mc -triple=tms340 -mcpu=tms34020 -show-encoding %s | FileCheck %s --check-prefix=ENC
; RUN: echo 73 02 80 00 01 e8 | llvm-mc -triple=tms340 -mcpu=tms34020 -disassemble --hex > %t
; RUN: FileCheck %s --check-prefix=DIS < %t
; RUN: llvm-mc -triple=tms340 -mcpu=tms34020 -show-encoding < %t | FileCheck %s --check-prefix=ENC
; RUN: echo MWAIT | not llvm-mc -triple=tms340 -mcpu=tms34010 2>&1 | FileCheck %s --check-prefix=CPU
; RUN: echo 80 00 | llvm-mc -triple=tms340 -mcpu=tms34010 -disassemble --hex 2>&1 | FileCheck %s --check-prefix=BAD
; RUN: echo 81 00 | llvm-mc -triple=tms340 -mcpu=tms34020 -disassemble --hex 2>&1 | FileCheck %s --check-prefix=BAD
; RUN: echo MWAIT 0 | not llvm-mc -triple=tms340 -mcpu=tms34020 2>&1 | FileCheck %s --check-prefix=OPERAND

; CPU: error: instruction requires: TMS34020
; BAD-NOT: MWAIT
; BAD: warning: invalid instruction encoding
; BAD-NOT: MWAIT
; OPERAND: error: expected newline

; ENC:      SETCDP{{.*}}encoding: [0x73,0x02]
; ENC-NEXT: MWAIT{{.*}}encoding: [0x80,0x00]
; ENC-NEXT: CVXYL A0, A1{{.*}}encoding: [0x01,0xe8]

; DIS:      SETCDP{{$}}
; DIS-NEXT: MWAIT{{$}}
; DIS-NEXT: CVXYL A0, A1{{$}}

        SETCDP
        mwait
        CVXYL A0,A1
