; RUN: llvm-mc -triple=tms340 -mcpu=tms34020 -show-encoding %s | FileCheck %s --check-prefix=ENC
; RUN: echo 60 08 40 09 | llvm-mc -triple=tms340 -mcpu=tms34020 -disassemble --hex > %t
; RUN: FileCheck %s --check-prefix=DIS < %t
; RUN: llvm-mc -triple=tms340 -mcpu=tms34020 -show-encoding < %t | FileCheck %s --check-prefix=ENC
; RUN: not llvm-mc -triple=tms340 -mcpu=tms34010 %s 2>&1 | FileCheck %s --check-prefix=CPU
; RUN: echo 60 08 | llvm-mc -triple=tms340 -mcpu=tms34010 -disassemble --hex 2>&1 | FileCheck %s --check-prefix=BAD
; RUN: echo RETM 0 | not llvm-mc -triple=tms340 -mcpu=tms34020 2>&1 | FileCheck %s --check-prefix=OPERAND

; CPU: error: instruction requires: TMS34020
; BAD-NOT: RETM
; BAD: warning: invalid instruction encoding
; BAD-NOT: RETM
; OPERAND: error: expected newline

; ENC:      RETM{{.*}}encoding: [0x60,0x08]
; ENC-NEXT: RETI{{.*}}encoding: [0x40,0x09]

; DIS:      RETM{{$}}
; DIS-NEXT: RETI{{$}}

        retm
        RETI
