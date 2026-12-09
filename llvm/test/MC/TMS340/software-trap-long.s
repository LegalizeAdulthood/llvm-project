; RUN: llvm-mc -triple=tms340 -mcpu=tms34020 -show-encoding %s | FileCheck %s --check-prefix=ENC
; RUN: echo 0f 08 00 80 0f 08 ff ff 0f 08 00 00 00 09 0f 08 20 00 0f 08 ff 7f 1f 09 | llvm-mc -triple=tms340 -mcpu=tms34020 -disassemble --hex > %t
; RUN: FileCheck %s --check-prefix=DIS < %t
; RUN: llvm-mc -triple=tms340 -mcpu=tms34020 -show-encoding < %t | FileCheck %s --check-prefix=ENC
; RUN: llvm-mc -triple=tms340 -mcpu=tms34020 -show-inst %s | FileCheck %s --check-prefix=MC
; RUN: echo 0f 08 00 80 0f 08 ff ff 0f 08 00 00 00 09 0f 08 20 00 0f 08 ff 7f 1f 09 | llvm-mc -triple=tms340 -mcpu=tms34020 -disassemble --hex -show-inst | FileCheck %s --check-prefix=MC
; RUN: echo TRAPL 0 | not llvm-mc -triple=tms340 -mcpu=tms34010 2>&1 | FileCheck %s --check-prefix=CPU
; RUN: echo 0f 08 00 03 | llvm-mc -triple=tms340 -mcpu=tms34010 -disassemble --hex 2>&1 | FileCheck %s --check-prefix=BAD

; CPU: error: instruction requires: TMS34020
; BAD-NOT: TRAPL
; BAD: warning: invalid instruction encoding
; BAD: NOP
; BAD-NOT: TRAPL

; ENC:      TRAPL -32768{{.*}}encoding: [0x0f,0x08,0x00,0x80]
; ENC-NEXT: TRAPL -1{{.*}}encoding: [0x0f,0x08,0xff,0xff]
; ENC-NEXT: TRAPL 0{{.*}}encoding: [0x0f,0x08,0x00,0x00]
; ENC-NEXT: TRAP 0{{.*}}encoding: [0x00,0x09]
; ENC-NEXT: TRAPL 32{{.*}}encoding: [0x0f,0x08,0x20,0x00]
; ENC-NEXT: TRAPL 32767{{.*}}encoding: [0x0f,0x08,0xff,0x7f]
; ENC-NEXT: TRAP 31{{.*}}encoding: [0x1f,0x09]

; DIS:      TRAPL -32768{{$}}
; DIS-NEXT: TRAPL -1{{$}}
; DIS-NEXT: TRAPL 0{{$}}
; DIS-NEXT: TRAP 0{{$}}
; DIS-NEXT: TRAPL 32{{$}}
; DIS-NEXT: TRAPL 32767{{$}}
; DIS-NEXT: TRAP 31{{$}}

; MC: TRAPL -32768{{.*}}<MCInst #{{[0-9]+}} TRAPL
; MC-NEXT: <MCOperand Imm:-32768>>
; MC: TRAPL 0{{.*}}<MCInst #{{[0-9]+}} TRAPL
; MC-NEXT: <MCOperand Imm:0>>
; MC: TRAP 0{{.*}}<MCInst #{{[0-9]+}} TRAP0>{{$}}

        trapl -32768
        TRAPL -1
        TRAPL 0
        TRAP 0
        TRAPL (1 << 5)
        TRAPL 32767
        TRAP 31
