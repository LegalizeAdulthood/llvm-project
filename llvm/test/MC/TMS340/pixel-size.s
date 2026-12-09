; RUN: llvm-mc -triple=tms340 -mcpu=tms34020 -show-encoding %s | FileCheck %s --check-prefix=ENC
; RUN: echo c0 02 de 02 a1 02 bf 02 8f 02 9e 02 | llvm-mc -triple=tms340 -mcpu=tms34020 -disassemble --hex > %t
; RUN: FileCheck %s --check-prefix=DIS < %t
; RUN: llvm-mc -triple=tms340 -mcpu=tms34020 -show-encoding < %t | FileCheck %s --check-prefix=ENC
; RUN: llvm-mc -triple=tms340 -mcpu=tms34020 -show-inst %s | FileCheck %s --check-prefix=MC
; RUN: echo c0 02 de 02 a1 02 bf 02 8f 02 9e 02 | llvm-mc -triple=tms340 -mcpu=tms34020 -disassemble --hex -show-inst | FileCheck %s --check-prefix=MC
; RUN: echo GETPS A0 | not llvm-mc -triple=tms340 -mcpu=tms34010 2>&1 | FileCheck %s --check-prefix=CPU
; RUN: echo EXGPS A0 | not llvm-mc -triple=tms340 -mcpu=tms34010 2>&1 | FileCheck %s --check-prefix=CPU
; RUN: echo RPIX A0 | not llvm-mc -triple=tms340 -mcpu=tms34010 2>&1 | FileCheck %s --check-prefix=CPU
; RUN: echo c0 02 | llvm-mc -triple=tms340 -mcpu=tms34010 -disassemble --hex 2>&1 | FileCheck %s --check-prefix=BAD
; RUN: echo a0 02 | llvm-mc -triple=tms340 -mcpu=tms34010 -disassemble --hex 2>&1 | FileCheck %s --check-prefix=BAD
; RUN: echo 80 02 | llvm-mc -triple=tms340 -mcpu=tms34010 -disassemble --hex 2>&1 | FileCheck %s --check-prefix=BAD

; CPU: error: instruction requires: TMS34020
; BAD-NOT: {{GETPS|EXGPS|RPIX}}
; BAD: warning: invalid instruction encoding
; BAD-NOT: {{GETPS|EXGPS|RPIX}}

; ENC:      GETPS A0{{.*}}encoding: [0xc0,0x02]
; ENC-NEXT: GETPS B14{{.*}}encoding: [0xde,0x02]
; ENC-NEXT: EXGPS A1{{.*}}encoding: [0xa1,0x02]
; ENC-NEXT: EXGPS B15{{.*}}encoding: [0xbf,0x02]
; ENC-NEXT: RPIX SP{{.*}}encoding: [0x8f,0x02]
; ENC-NEXT: RPIX B14{{.*}}encoding: [0x9e,0x02]

; DIS:      GETPS A0{{$}}
; DIS-NEXT: GETPS B14{{$}}
; DIS-NEXT: EXGPS A1{{$}}
; DIS-NEXT: EXGPS B15{{$}}
; DIS-NEXT: RPIX SP{{$}}
; DIS-NEXT: RPIX B14{{$}}

; MC: GETPS B14{{.*}}<MCInst #{{[0-9]+}} GETPS
; MC-NEXT: <MCOperand Reg:B14>>
; MC: EXGPS B15{{.*}}<MCInst #{{[0-9]+}} EXGPS
; MC-NEXT: <MCOperand Reg:B15>
; MC-NEXT: <MCOperand Reg:B15>>
; MC: RPIX SP{{.*}}<MCInst #{{[0-9]+}} RPIX
; MC-NEXT: <MCOperand Reg:SP>
; MC-NEXT: <MCOperand Reg:SP>>

        getps A0
        GETPS B14
        EXGPS A1
        EXGPS B15
        RPIX A15
        RPIX B14
