; RUN: llvm-mc -triple=tms340 -mcpu=tms34010 -show-encoding %s | FileCheck %s --check-prefix=ENC
; RUN: echo 2e 40 d0 41 c1 43 f3 43 6f 44 7f 44 e0 47 1e 46 c0 49 ff 49 ef 41 \
; RUN:   | llvm-mc -triple=tms340 -mcpu=tms34010 -disassemble --hex > %t
; RUN: FileCheck %s --check-prefix=DIS < %t
; RUN: llvm-mc -triple=tms340 -mcpu=tms34010 -show-encoding < %t | FileCheck %s --check-prefix=ENC

; RUN: llvm-mc -triple=tms340 -mcpu=tms34020 -show-encoding %s | FileCheck %s --check-prefix=ENC
; RUN: echo 2e 40 d0 41 c1 43 f3 43 6f 44 7f 44 e0 47 1e 46 c0 49 ff 49 ef 41 \
; RUN:   | llvm-mc -triple=tms340 -mcpu=tms34020 -disassemble --hex > %t
; RUN: FileCheck %s --check-prefix=DIS < %t
; RUN: llvm-mc -triple=tms340 -mcpu=tms34020 -show-encoding < %t | FileCheck %s --check-prefix=ENC

; RUN: llvm-mc -triple=tms340 -show-inst %s | FileCheck %s --check-prefix=MC
; RUN: echo 2e 40 c0 49 | llvm-mc -triple=tms340 -disassemble --hex \
; RUN:   -show-inst | FileCheck %s --check-prefix=MC

; MC:      <MCInst #{{[0-9]+}} ADDrr
; MC-NEXT: <MCOperand Reg:A14>
; MC-NEXT: <MCOperand Reg:A14>
; MC-NEXT: <MCOperand Reg:A1>>
; MC:      <MCInst #{{[0-9]+}} CMPrr
; MC-NEXT: <MCOperand Reg:A0>
; MC-NEXT: <MCOperand Reg:A14>>

; TI TMS34010 User's Guide, pp. 12-36, 12-37, 12-53, 12-247, and 12-248.
; TI TMS34020 User's Guide, pp. 13-33, 13-34, 13-80, 13-241, and 13-242.
; Each word contains a seven-bit opcode, SSSS, R, and DDDD. The base
; words for ADD, ADDC, SUB, SUBB, and CMP are 4000h, 4200h, 4400h,
; 4600h, and 4800h. R selects the common register file.

; ENC:      ADD A1, A14{{.*}}encoding: [0x2e,0x40]
; ENC-NEXT: ADD B14, B0{{.*}}encoding: [0xd0,0x41]
; ENC-NEXT: ADDC A14, A1{{.*}}encoding: [0xc1,0x43]
; ENC-NEXT: ADDC B15, B3{{.*}}encoding: [0xf3,0x43]
; ENC-NEXT: SUB A3, SP{{.*}}encoding: [0x6f,0x44]
; ENC-NEXT: SUB B3, B15{{.*}}encoding: [0x7f,0x44]
; ENC-NEXT: SUBB SP, A0{{.*}}encoding: [0xe0,0x47]
; ENC-NEXT: SUBB B0, B14{{.*}}encoding: [0x1e,0x46]
; ENC-NEXT: CMP A14, A0{{.*}}encoding: [0xc0,0x49]
; ENC-NEXT: CMP B15, B15{{.*}}encoding: [0xff,0x49]
; ENC-NEXT: ADD SP, SP{{.*}}encoding: [0xef,0x41]

; DIS:      ADD A1, A14{{$}}
; DIS-NEXT: ADD B14, B0{{$}}
; DIS-NEXT: ADDC A14, A1{{$}}
; DIS-NEXT: ADDC B15, B3{{$}}
; DIS-NEXT: SUB A3, SP{{$}}
; DIS-NEXT: SUB B3, B15{{$}}
; DIS-NEXT: SUBB SP, A0{{$}}
; DIS-NEXT: SUBB B0, B14{{$}}
; DIS-NEXT: CMP A14, A0{{$}}
; DIS-NEXT: CMP B15, B15{{$}}
; DIS-NEXT: ADD SP, SP{{$}}

        ADD A1, A14
        add b14, b0
        ADDC A14, A1
        ADDC sp, B3
        SUB A3, SP
        SUB B3, SP
        SUBB A15, A0
        SUBB B0, B14
        CMP A14, A0
        CMP B15, SP
        ADD SP, SP
