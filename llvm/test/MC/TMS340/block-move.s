; RUN: llvm-mc -triple=tms340 -mcpu=tms34020 -show-encoding %s | FileCheck %s --check-prefix=ENC
; RUN: echo f0 00 f1 00 f2 00 f3 00 | llvm-mc -triple=tms340 -mcpu=tms34020 -disassemble --hex > %t
; RUN: FileCheck %s --check-prefix=DIS < %t
; RUN: llvm-mc -triple=tms340 -mcpu=tms34020 -show-encoding < %t | FileCheck %s --check-prefix=ENC
; RUN: llvm-mc -triple=tms340 -mcpu=tms34020 -show-inst %s | FileCheck %s --check-prefix=MC
; RUN: echo f0 00 f1 00 f2 00 f3 00 | llvm-mc -triple=tms340 -mcpu=tms34020 -disassemble --hex -show-inst | FileCheck %s --check-prefix=MC
; RUN: echo BLMOVE 0, 0 | not llvm-mc -triple=tms340 -mcpu=tms34010 2>&1 | FileCheck %s --check-prefix=CPU
; RUN: echo f0 00 | llvm-mc -triple=tms340 -mcpu=tms34010 -disassemble --hex 2>&1 | FileCheck %s --check-prefix=BAD
; RUN: echo f3 00 | llvm-mc -triple=tms340 -mcpu=tms34010 -disassemble --hex 2>&1 | FileCheck %s --check-prefix=BAD

; CPU: error: instruction requires: TMS34020
; BAD-NOT: BLMOVE
; BAD: warning: invalid instruction encoding
; BAD-NOT: BLMOVE

; ENC:      BLMOVE 0, 0{{.*}}encoding: [0xf0,0x00]
; ENC-NEXT: BLMOVE 0, 1{{.*}}encoding: [0xf1,0x00]
; ENC-NEXT: BLMOVE 1, 0{{.*}}encoding: [0xf2,0x00]
; ENC-NEXT: BLMOVE 1, 1{{.*}}encoding: [0xf3,0x00]

; DIS:      BLMOVE 0, 0{{$}}
; DIS-NEXT: BLMOVE 0, 1{{$}}
; DIS-NEXT: BLMOVE 1, 0{{$}}
; DIS-NEXT: BLMOVE 1, 1{{$}}

; MC: BLMOVE 0, 1{{.*}}<MCInst #{{[0-9]+}} BLMOVE
; MC-NEXT: <MCOperand Imm:1>
; MC-NEXT: <MCOperand Imm:0>>

        blmove 0,0
        BLMOVE 0,1
        BLMOVE 1,0
        BLMOVE (2-1),1
