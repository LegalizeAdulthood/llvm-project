; RUN: llvm-mc -triple=tms340 -mcpu=tms34020 -show-encoding %s | FileCheck %s --check-prefix=ENC
; RUN: echo 57 0c 1a df | llvm-mc -triple=tms340 -mcpu=tms34020 -disassemble --hex > %t
; RUN: FileCheck %s --check-prefix=DIS < %t
; RUN: llvm-mc -triple=tms340 -mcpu=tms34020 -show-encoding < %t | FileCheck %s --check-prefix=ENC
; RUN: echo LINIT | not llvm-mc -triple=tms340 -mcpu=tms34010 2>&1 | FileCheck %s --check-prefix=CPU
; RUN: echo 57 0c | llvm-mc -triple=tms340 -mcpu=tms34010 -disassemble --hex 2>&1 | FileCheck %s --check-prefix=BAD
; RUN: echo LINIT B7 | not llvm-mc -triple=tms340 -mcpu=tms34020 2>&1 | FileCheck %s --check-prefix=OPERAND

; CPU: error: instruction requires: TMS34020
; BAD-NOT: LINIT
; BAD: warning: invalid instruction encoding
; BAD-NOT: LINIT
; OPERAND: error: expected newline

; ENC:      LINIT{{.*}}encoding: [0x57,0x0c]
; ENC-NEXT: LINE 0{{.*}}encoding: [0x1a,0xdf]

; DIS:      LINIT{{$}}
; DIS-NEXT: LINE 0{{$}}

        linit
        LINE 0
