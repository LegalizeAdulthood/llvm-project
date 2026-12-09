; RUN: llvm-mc -triple=tms340 -mcpu=tms34020 -show-encoding %s | FileCheck %s --check-prefix=ENC
; RUN: echo 20 34 10 36 fe 37 0f 34 1f 34 | llvm-mc -triple=tms340 -mcpu=tms34020 -disassemble --hex > %t
; RUN: FileCheck %s --check-prefix=DIS < %t
; RUN: llvm-mc -triple=tms340 -mcpu=tms34020 -show-encoding < %t | FileCheck %s --check-prefix=ENC
; RUN: llvm-mc -triple=tms340 -mcpu=tms34020 -show-inst %s | FileCheck %s --check-prefix=MC
; RUN: echo 20 34 10 36 fe 37 0f 34 1f 34 | llvm-mc -triple=tms340 -mcpu=tms34020 -disassemble --hex -show-inst | FileCheck %s --check-prefix=MC
; RUN: echo CMPK 1, A0 | not llvm-mc -triple=tms340 -mcpu=tms34010 2>&1 | FileCheck %s --check-prefix=CPU
; RUN: echo 20 34 | llvm-mc -triple=tms340 -mcpu=tms34010 -disassemble --hex 2>&1 | FileCheck %s --check-prefix=BAD
; RUN: echo 1f 34 | llvm-mc -triple=tms340 -mcpu=tms34010 -disassemble --hex 2>&1 | FileCheck %s --check-prefix=BAD

; CPU: error: instruction requires: TMS34020
; BAD-NOT: CMPK
; BAD: warning: invalid instruction encoding
; BAD-NOT: CMPK

; ENC:      CMPK 1, A0{{.*}}encoding: [0x20,0x34]
; ENC-NEXT: CMPK 16, B0{{.*}}encoding: [0x10,0x36]
; ENC-NEXT: CMPK 31, B14{{.*}}encoding: [0xfe,0x37]
; ENC-NEXT: CMPK 32, SP{{.*}}encoding: [0x0f,0x34]
; ENC-NEXT: CMPK 32, B15{{.*}}encoding: [0x1f,0x34]

; DIS:      CMPK 1, A0{{$}}
; DIS-NEXT: CMPK 16, B0{{$}}
; DIS-NEXT: CMPK 31, B14{{$}}
; DIS-NEXT: CMPK 32, SP{{$}}
; DIS-NEXT: CMPK 32, B15{{$}}

; MC: CMPK 32, SP{{.*}}<MCInst #{{[0-9]+}} CMPK
; MC-NEXT: <MCOperand Reg:SP>
; MC-NEXT: <MCOperand Imm:32>>

        cmpk 1,a0
        CMPK (4 << 2),B0
        CMPK 31,B14
        CMPK 32,A15
        CMPK 32,B15
