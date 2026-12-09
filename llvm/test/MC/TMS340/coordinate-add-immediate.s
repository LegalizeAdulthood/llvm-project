; RUN: llvm-mc -triple=tms340 -mcpu=tms34020 -show-encoding %s | FileCheck %s --check-prefix=ENC
; RUN: echo 00 0c 00 00 00 00 17 0c 78 56 34 12 0f 0c ff ff ff ff 1f 0c 00 00 00 80 0e 0c ff ff ff 7f 00 03 | llvm-mc -triple=tms340 -mcpu=tms34020 -disassemble --hex > %t
; RUN: FileCheck %s --check-prefix=DIS < %t
; RUN: llvm-mc -triple=tms340 -mcpu=tms34020 -show-encoding < %t | FileCheck %s --check-prefix=ENC
; RUN: llvm-mc -triple=tms340 -mcpu=tms34020 -show-inst %s | FileCheck %s --check-prefix=MC
; RUN: echo 00 0c 00 00 00 00 17 0c 78 56 34 12 0f 0c ff ff ff ff 1f 0c 00 00 00 80 0e 0c ff ff ff 7f 00 03 | llvm-mc -triple=tms340 -mcpu=tms34020 -disassemble --hex -show-inst | FileCheck %s --check-prefix=MC
; RUN: echo ADDXYI 0, A0 | not llvm-mc -triple=tms340 -mcpu=tms34010 2>&1 | FileCheck %s --check-prefix=CPU
; RUN: echo 00 0c 00 03 | llvm-mc -triple=tms340 -mcpu=tms34010 -disassemble --hex 2>&1 | FileCheck %s --check-prefix=BAD

; CPU: error: instruction requires: TMS34020
; BAD-NOT: ADDXYI
; BAD: warning: invalid instruction encoding
; BAD: NOP
; BAD-NOT: ADDXYI

; ENC:      ADDXYI 0, A0{{.*}}encoding: [0x00,0x0c,0x00,0x00,0x00,0x00]
; ENC-NEXT: ADDXYI 305419896, B7{{.*}}encoding: [0x17,0x0c,0x78,0x56,0x34,0x12]
; ENC-NEXT: ADDXYI -1, SP{{.*}}encoding: [0x0f,0x0c,0xff,0xff,0xff,0xff]
; ENC-NEXT: ADDXYI -2147483648, B15{{.*}}encoding: [0x1f,0x0c,0x00,0x00,0x00,0x80]
; ENC-NEXT: ADDXYI 2147483647, A14{{.*}}encoding: [0x0e,0x0c,0xff,0xff,0xff,0x7f]
; ENC-NEXT: NOP{{.*}}encoding: [0x00,0x03]

; DIS:      ADDXYI 0, A0{{$}}
; DIS-NEXT: ADDXYI 305419896, B7{{$}}
; DIS-NEXT: ADDXYI -1, SP{{$}}
; DIS-NEXT: ADDXYI -2147483648, B15{{$}}
; DIS-NEXT: ADDXYI 2147483647, A14{{$}}
; DIS-NEXT: NOP{{$}}

; MC: ADDXYI 0, A0{{.*}}<MCInst #{{[0-9]+}} ADDXYI
; MC-NEXT: <MCOperand Reg:A0>
; MC-NEXT: <MCOperand Reg:A0>
; MC-NEXT: <MCOperand Imm:0>>
; MC: ADDXYI -2147483648, B15{{.*}}<MCInst #{{[0-9]+}} ADDXYI
; MC-NEXT: <MCOperand Reg:B15>
; MC-NEXT: <MCOperand Reg:B15>
; MC-NEXT: <MCOperand Imm:-2147483648>>

        addxyi 0, a0
        ADDXYI 0x12345678,B7
        ADDXYI 0xffffffff,SP
        ADDXYI -2147483648,B15
        ADDXYI 0x7fffffff,A14
        NOP
