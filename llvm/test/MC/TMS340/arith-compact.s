; RUN: llvm-mc -triple=tms340 -mcpu=tms34010 -show-encoding %s | FileCheck %s --check-prefix=ENC
; RUN: echo 20 10 1e 10 ee 13 b3 10 30 14 0f 14 ff 17 a3 14 20 10 3f 10 30 14 2f 14 \
; RUN:   | llvm-mc -triple=tms340 -mcpu=tms34010 -disassemble --hex > %t
; RUN: FileCheck %s --check-prefix=DIS < %t
; RUN: llvm-mc -triple=tms340 -mcpu=tms34010 -show-encoding < %t | FileCheck %s --check-prefix=ENC

; RUN: llvm-mc -triple=tms340 -mcpu=tms34020 -show-encoding %s | FileCheck %s --check-prefix=ENC
; RUN: echo 20 10 1e 10 ee 13 b3 10 30 14 0f 14 ff 17 a3 14 20 10 3f 10 30 14 2f 14 \
; RUN:   | llvm-mc -triple=tms340 -mcpu=tms34020 -disassemble --hex > %t
; RUN: FileCheck %s --check-prefix=DIS < %t
; RUN: llvm-mc -triple=tms340 -mcpu=tms34020 -show-encoding < %t | FileCheck %s --check-prefix=ENC

; RUN: llvm-mc -triple=tms340 -show-inst %s | FileCheck %s --check-prefix=MC
; RUN: echo 20 10 30 14 | llvm-mc -triple=tms340 -disassemble --hex \
; RUN:   -show-inst | FileCheck %s --check-prefix=MC

; MC:      <MCInst #{{[0-9]+}} ADDK
; MC-NEXT: <MCOperand Reg:A0>
; MC-NEXT: <MCOperand Reg:A0>
; MC-NEXT: <MCOperand Imm:1>>
; MC:      <MCInst #{{[0-9]+}} SUBK
; MC-NEXT: <MCOperand Reg:B0>
; MC-NEXT: <MCOperand Reg:B0>
; MC-NEXT: <MCOperand Imm:1>>

; TI TMS34010 User's Guide, pp. 12-40, 12-61, 12-91, and 12-251.
; TI TMS34020 User's Guide, pp. 13-37, 13-94, 13-134, and 13-245.
; The six-bit opcodes for ADDK and SUBK are 000100 and 000101,
; followed by KKKKK R DDDD. K=32 uses a zero field. INC and DEC use K=1.

; ENC:      ADDK 1, A0{{.*}}encoding: [0x20,0x10]
; ENC-NEXT: ADDK 32, B14{{.*}}encoding: [0x1e,0x10]
; ENC-NEXT: ADDK 31, A14{{.*}}encoding: [0xee,0x13]
; ENC-NEXT: ADDK 5, B3{{.*}}encoding: [0xb3,0x10]
; ENC-NEXT: SUBK 1, B0{{.*}}encoding: [0x30,0x14]
; ENC-NEXT: SUBK 32, SP{{.*}}encoding: [0x0f,0x14]
; ENC-NEXT: SUBK 31, B15{{.*}}encoding: [0xff,0x17]
; ENC-NEXT: SUBK 5, A3{{.*}}encoding: [0xa3,0x14]
; ENC-NEXT: ADDK 1, A0{{.*}}encoding: [0x20,0x10]
; ENC-NEXT: ADDK 1, B15{{.*}}encoding: [0x3f,0x10]
; ENC-NEXT: SUBK 1, B0{{.*}}encoding: [0x30,0x14]
; ENC-NEXT: SUBK 1, SP{{.*}}encoding: [0x2f,0x14]

; DIS:      ADDK 1, A0{{$}}
; DIS-NEXT: ADDK 32, B14{{$}}
; DIS-NEXT: ADDK 31, A14{{$}}
; DIS-NEXT: ADDK 5, B3{{$}}
; DIS-NEXT: SUBK 1, B0{{$}}
; DIS-NEXT: SUBK 32, SP{{$}}
; DIS-NEXT: SUBK 31, B15{{$}}
; DIS-NEXT: SUBK 5, A3{{$}}
; DIS-NEXT: ADDK 1, A0{{$}}
; DIS-NEXT: ADDK 1, B15{{$}}
; DIS-NEXT: SUBK 1, B0{{$}}
; DIS-NEXT: SUBK 1, SP{{$}}

        ADDK 1, A0
        ADDK 32, B14
        addk 31, a14
        ADDK 5, B3
        SUBK 1, B0
        SUBK 32, SP
        SUBK 31, B15
        SUBK (4+1), A3
        INC A0
        inc B15
        DEC B0
        DEC A15
