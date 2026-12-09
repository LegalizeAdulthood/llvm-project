; RUN: llvm-mc -triple=tms340 -mcpu=tms34020 -show-encoding %s | FileCheck %s --check-prefix=ENC
; RUN: echo 01 ea d0 eb fe eb 60 0a 7a 0a 6f 0a 7f 0a | llvm-mc -triple=tms340 -mcpu=tms34020 -disassemble --hex > %t
; RUN: FileCheck %s --check-prefix=DIS < %t
; RUN: llvm-mc -triple=tms340 -mcpu=tms34020 -show-encoding < %t | FileCheck %s --check-prefix=ENC
; RUN: llvm-mc -triple=tms340 -mcpu=tms34020 -show-inst %s | FileCheck %s --check-prefix=MC
; RUN: echo 01 ea d0 eb fe eb 60 0a 7a 0a 6f 0a 7f 0a | llvm-mc -triple=tms340 -mcpu=tms34020 -disassemble --hex -show-inst | FileCheck %s --check-prefix=MC
; RUN: echo CVSXYL A0, A1 | not llvm-mc -triple=tms340 -mcpu=tms34010 2>&1 | FileCheck %s --check-prefix=CPU
; RUN: echo CVMXYL A0 | not llvm-mc -triple=tms340 -mcpu=tms34010 2>&1 | FileCheck %s --check-prefix=CPU
; RUN: echo 01 ea | llvm-mc -triple=tms340 -mcpu=tms34010 -disassemble --hex 2>&1 | FileCheck %s --check-prefix=BAD
; RUN: echo 60 0a | llvm-mc -triple=tms340 -mcpu=tms34010 -disassemble --hex 2>&1 | FileCheck %s --check-prefix=BAD

; CPU: error: instruction requires: TMS34020
; BAD-NOT: {{CVSXYL|CVMXYL}}
; BAD: warning: invalid instruction encoding
; BAD-NOT: {{CVSXYL|CVMXYL}}

; ENC:      CVSXYL A0, A1{{.*}}encoding: [0x01,0xea]
; ENC-NEXT: CVSXYL B14, B0{{.*}}encoding: [0xd0,0xeb]
; ENC-NEXT: CVSXYL B15, B14{{.*}}encoding: [0xfe,0xeb]
; ENC-NEXT: CVMXYL A0{{.*}}encoding: [0x60,0x0a]
; ENC-NEXT: CVMXYL B10{{.*}}encoding: [0x7a,0x0a]
; ENC-NEXT: CVMXYL SP{{.*}}encoding: [0x6f,0x0a]
; ENC-NEXT: CVMXYL B15{{.*}}encoding: [0x7f,0x0a]

; DIS:      CVSXYL A0, A1{{$}}
; DIS-NEXT: CVSXYL B14, B0{{$}}
; DIS-NEXT: CVSXYL B15, B14{{$}}
; DIS-NEXT: CVMXYL A0{{$}}
; DIS-NEXT: CVMXYL B10{{$}}
; DIS-NEXT: CVMXYL SP{{$}}
; DIS-NEXT: CVMXYL B15{{$}}

; MC: CVSXYL B14, B0{{.*}}<MCInst #{{[0-9]+}} CVSXYLrr
; MC-NEXT: <MCOperand Reg:B0>
; MC-NEXT: <MCOperand Reg:B0>
; MC-NEXT: <MCOperand Reg:B14>>
; MC: CVMXYL B15{{.*}}<MCInst #{{[0-9]+}} CVMXYL
; MC-NEXT: <MCOperand Reg:B15>
; MC-NEXT: <MCOperand Reg:B15>>

        cvsxyl A0,A1
        CVSXYL B14,B0
        CVSXYL SP,B14
        CVMXYL A0
        CVMXYL B10
        CVMXYL A15
        CVMXYL B15
