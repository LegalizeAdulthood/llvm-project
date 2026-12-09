; RUN: llvm-mc -triple=tms340 -mcpu=tms34020 -show-encoding %s | FileCheck %s --check-prefix=ENC
; RUN: echo 80 0a 9e 0a 8f 0a 9f 0a | llvm-mc -triple=tms340 -mcpu=tms34020 -disassemble --hex > %t
; RUN: FileCheck %s --check-prefix=DIS < %t
; RUN: llvm-mc -triple=tms340 -mcpu=tms34020 -show-encoding < %t | FileCheck %s --check-prefix=ENC
; RUN: llvm-mc -triple=tms340 -mcpu=tms34020 -show-inst %s | FileCheck %s --check-prefix=MC
; RUN: echo 80 0a 9e 0a 8f 0a 9f 0a | llvm-mc -triple=tms340 -mcpu=tms34020 -disassemble --hex -show-inst | FileCheck %s --check-prefix=MC
; RUN: echo CVDXYL A0 | not llvm-mc -triple=tms340 -mcpu=tms34010 2>&1 | FileCheck %s --check-prefix=CPU
; RUN: echo 80 0a | llvm-mc -triple=tms340 -mcpu=tms34010 -disassemble --hex 2>&1 | FileCheck %s --check-prefix=BAD

; CPU: error: instruction requires: TMS34020
; BAD-NOT: CVDXYL
; BAD: warning: invalid instruction encoding
; BAD-NOT: CVDXYL

; ENC:      CVDXYL A0{{.*}}encoding: [0x80,0x0a]
; ENC-NEXT: CVDXYL B14{{.*}}encoding: [0x9e,0x0a]
; ENC-NEXT: CVDXYL SP{{.*}}encoding: [0x8f,0x0a]
; ENC-NEXT: CVDXYL B15{{.*}}encoding: [0x9f,0x0a]

; DIS:      CVDXYL A0{{$}}
; DIS-NEXT: CVDXYL B14{{$}}
; DIS-NEXT: CVDXYL SP{{$}}
; DIS-NEXT: CVDXYL B15{{$}}

; MC: CVDXYL B14{{.*}}<MCInst #{{[0-9]+}} CVDXYL
; MC-NEXT: <MCOperand Reg:B14>
; MC-NEXT: <MCOperand Reg:B14>>

        cvdxyl A0
        CVDXYL B14
        CVDXYL A15
        CVDXYL B15
