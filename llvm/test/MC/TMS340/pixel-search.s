; RUN: llvm-mc -triple=tms340 -mcpu=tms34020 -show-encoding %s | FileCheck %s --check-prefix=ENC
; RUN: echo bb 0a db 0a 00 03 | llvm-mc -triple=tms340 -mcpu=tms34020 -disassemble --hex > %t
; RUN: FileCheck %s --check-prefix=DIS < %t
; RUN: llvm-mc -triple=tms340 -mcpu=tms34020 -show-encoding < %t | FileCheck %s --check-prefix=ENC
; RUN: echo FPIXEQ | not llvm-mc -triple=tms340 -mcpu=tms34010 2>&1 | FileCheck %s --check-prefix=CPU
; RUN: echo FPIXNE | not llvm-mc -triple=tms340 -mcpu=tms34010 2>&1 | FileCheck %s --check-prefix=CPU
; RUN: echo bb 0a | llvm-mc -triple=tms340 -mcpu=tms34010 -disassemble --hex 2>&1 | FileCheck %s --check-prefix=BAD
; RUN: echo db 0a | llvm-mc -triple=tms340 -mcpu=tms34010 -disassemble --hex 2>&1 | FileCheck %s --check-prefix=BAD
; RUN: echo FPIXEQ B10 | not llvm-mc -triple=tms340 -mcpu=tms34020 2>&1 | FileCheck %s --check-prefix=OPERAND
; RUN: echo FPIXNE 0 | not llvm-mc -triple=tms340 -mcpu=tms34020 2>&1 | FileCheck %s --check-prefix=OPERAND

; CPU: error: instruction requires: TMS34020
; BAD-NOT: {{FPIXEQ|FPIXNE}}
; BAD: warning: invalid instruction encoding
; BAD-NOT: {{FPIXEQ|FPIXNE}}
; OPERAND: error: expected newline

; ENC:      FPIXEQ{{.*}}encoding: [0xbb,0x0a]
; ENC-NEXT: FPIXNE{{.*}}encoding: [0xdb,0x0a]
; ENC-NEXT: NOP{{.*}}encoding: [0x00,0x03]

; DIS:      FPIXEQ{{$}}
; DIS-NEXT: FPIXNE{{$}}
; DIS-NEXT: NOP{{$}}

        fpixeq
        fpixne
        NOP
