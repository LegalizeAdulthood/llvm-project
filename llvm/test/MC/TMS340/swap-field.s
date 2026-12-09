; RUN: llvm-mc -triple=tms340 -mcpu=tms34020 -show-encoding %s | FileCheck %s --check-prefix=ENC
; RUN: echo 20 7e d0 7f fe 7f e0 7f ff 7f | llvm-mc -triple=tms340 -mcpu=tms34020 -disassemble --hex > %t
; RUN: FileCheck %s --check-prefix=DIS < %t
; RUN: llvm-mc -triple=tms340 -mcpu=tms34020 -show-encoding < %t | FileCheck %s --check-prefix=ENC
; RUN: llvm-mc -triple=tms340 -mcpu=tms34020 -show-inst %s | FileCheck %s --check-prefix=MC
; RUN: echo 20 7e d0 7f fe 7f e0 7f ff 7f | llvm-mc -triple=tms340 -mcpu=tms34020 -disassemble --hex -show-inst | FileCheck %s --check-prefix=MC
; RUN: echo SWAPF *A1, A0, 0 | not llvm-mc -triple=tms340 -mcpu=tms34010 2>&1 | FileCheck %s --check-prefix=CPU
; RUN: echo 20 7e | llvm-mc -triple=tms340 -mcpu=tms34010 -disassemble --hex 2>&1 | FileCheck %s --check-prefix=BAD
; RUN: echo ff 7f | llvm-mc -triple=tms340 -mcpu=tms34010 -disassemble --hex 2>&1 | FileCheck %s --check-prefix=BAD

; CPU: error: instruction requires: TMS34020
; BAD-NOT: SWAPF
; BAD: warning: invalid instruction encoding
; BAD-NOT: SWAPF

; ENC:      SWAPF *A1, A0, 0{{.*}}encoding: [0x20,0x7e]
; ENC-NEXT: SWAPF *B14, B0, 0{{.*}}encoding: [0xd0,0x7f]
; ENC-NEXT: SWAPF *B15, B14, 0{{.*}}encoding: [0xfe,0x7f]
; ENC-NEXT: SWAPF *SP, A0, 0{{.*}}encoding: [0xe0,0x7f]
; ENC-NEXT: SWAPF *B15, B15, 0{{.*}}encoding: [0xff,0x7f]

; DIS:      SWAPF *A1, A0, 0{{$}}
; DIS-NEXT: SWAPF *B14, B0, 0{{$}}
; DIS-NEXT: SWAPF *B15, B14, 0{{$}}
; DIS-NEXT: SWAPF *SP, A0, 0{{$}}
; DIS-NEXT: SWAPF *B15, B15, 0{{$}}

; MC: SWAPF *B15, B14, 0{{.*}}<MCInst #{{[0-9]+}} SWAPF
; MC-NEXT: <MCOperand Reg:B14>
; MC-NEXT: <MCOperand Reg:B14>
; MC-NEXT: <MCOperand Reg:B15>>

        swapf *a1,A0,0
        SWAPF *B14,B0
        SWAPF *SP,B14,0
        SWAPF *A15,A0
        SWAPF *B15,B15,(1-1)
