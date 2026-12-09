; RUN: llvm-mc -triple=tms340 -mcpu=tms34020 -show-encoding %s | FileCheck %s --check-prefix=ENC
; RUN: echo 73 02 51 02 fb 02 | llvm-mc -triple=tms340 -mcpu=tms34020 -disassemble --hex > %t
; RUN: FileCheck %s --check-prefix=DIS < %t
; RUN: llvm-mc -triple=tms340 -mcpu=tms34020 -show-encoding < %t | FileCheck %s --check-prefix=ENC
; RUN: echo SETCDP | not llvm-mc -triple=tms340 -mcpu=tms34010 2>&1 | FileCheck %s --check-prefix=CPU
; RUN: echo 73 02 | llvm-mc -triple=tms340 -mcpu=tms34010 -disassemble --hex 2>&1 | FileCheck %s --check-prefix=BAD
; RUN: echo SETCDP 0 | not llvm-mc -triple=tms340 -mcpu=tms34020 2>&1 | FileCheck %s --check-prefix=OPERAND
; RUN: echo SETCSP | not llvm-mc -triple=tms340 -mcpu=tms34010 2>&1 | FileCheck %s --check-prefix=CPU
; RUN: echo 51 02 | llvm-mc -triple=tms340 -mcpu=tms34010 -disassemble --hex 2>&1 | FileCheck %s --check-prefix=BAD
; RUN: echo SETCSP 0 | not llvm-mc -triple=tms340 -mcpu=tms34020 2>&1 | FileCheck %s --check-prefix=OPERAND
; RUN: echo SETCMP | not llvm-mc -triple=tms340 -mcpu=tms34010 2>&1 | FileCheck %s --check-prefix=CPU
; RUN: echo fb 02 | llvm-mc -triple=tms340 -mcpu=tms34010 -disassemble --hex 2>&1 | FileCheck %s --check-prefix=BAD
; RUN: echo SETCMP 0 | not llvm-mc -triple=tms340 -mcpu=tms34020 2>&1 | FileCheck %s --check-prefix=OPERAND

; CPU: error: instruction requires: TMS34020
; BAD-NOT: {{SETCDP|SETCSP|SETCMP}}
; BAD: warning: invalid instruction encoding
; BAD-NOT: {{SETCDP|SETCSP|SETCMP}}
; OPERAND: error: expected newline

; ENC:      SETCDP{{.*}}encoding: [0x73,0x02]
; ENC-NEXT: SETCSP{{.*}}encoding: [0x51,0x02]
; ENC-NEXT: SETCMP{{.*}}encoding: [0xfb,0x02]

; DIS:      SETCDP{{$}}
; DIS-NEXT: SETCSP{{$}}
; DIS-NEXT: SETCMP{{$}}

        setcdp
        SETCSP
        SETCMP
