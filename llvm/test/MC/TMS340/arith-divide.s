; RUN: llvm-mc -triple=tms340 -mcpu=tms34010 -show-encoding -verify %s | FileCheck %s --check-prefix=ENC
; RUN: echo 22 58 bc 59 85 58 95 58 0e 58 1e 58 f1 59 62 5a d4 5a c7 5a 19 5b 0e 5a 1e 5a 3f 5a 2f 5a \
; RUN:   | llvm-mc -triple=tms340 -mcpu=tms34010 -disassemble --hex > %t
; RUN: FileCheck %s --check-prefix=DIS < %t
; RUN: llvm-mc -triple=tms340 -mcpu=tms34010 -show-encoding < %t | FileCheck %s --check-prefix=ENC

; RUN: llvm-mc -triple=tms340 -mcpu=tms34020 -show-encoding -verify %s | FileCheck %s --check-prefix=ENC
; RUN: echo 22 58 bc 59 85 58 95 58 0e 58 1e 58 f1 59 62 5a d4 5a c7 5a 19 5b 0e 5a 1e 5a 3f 5a 2f 5a \
; RUN:   | llvm-mc -triple=tms340 -mcpu=tms34020 -disassemble --hex > %t
; RUN: FileCheck %s --check-prefix=DIS < %t
; RUN: llvm-mc -triple=tms340 -mcpu=tms34020 -show-encoding < %t | FileCheck %s --check-prefix=ENC

; RUN: llvm-mc -triple=tms340 -show-inst -verify %s | FileCheck %s --check-prefix=MC
; RUN: echo 22 58 19 5b | llvm-mc -triple=tms340 -disassemble --hex \
; RUN:   -show-inst | FileCheck %s --check-prefix=MC

; MC:      DIVS A1, A2{{.*}}<MCInst #{{[0-9]+}} DIVSrr
; MC-NEXT: <MCOperand Reg:A2>
; MC-NEXT: <MCOperand Reg:A2>
; MC-NEXT: <MCOperand Reg:A1>>
; MC:      DIVU B8, B9{{.*}}<MCInst #{{[0-9]+}} DIVUrr
; MC-NEXT: <MCOperand Reg:B9>
; MC-NEXT: <MCOperand Reg:B9>
; MC-NEXT: <MCOperand Reg:B8>>

; TI TMS34010 User's Guide, pp. 12-63 and 12-65, and TMS34020
; User's Guide, pp. 13-96 and 13-98. The opcode words start at
; 5800h (DIVS) or 5A00h (DIVU), followed by SSSS R DDDD.
; An even destination selects a pair. TI documents a warning for
; A14 and B14 because the remainder is written to SP.

; ENC:      DIVS A1, A2{{.*}}encoding: [0x22,0x58]
; ENC-NEXT: DIVS B13, B12{{.*}}encoding: [0xbc,0x59]
; ENC-NEXT: DIVS A4, A5{{.*}}encoding: [0x85,0x58]
; ENC-NEXT: DIVS B4, B5{{.*}}encoding: [0x95,0x58]
; ENC-NEXT: DIVS A0, A14{{.*}}encoding: [0x0e,0x58]
; ENC-NEXT: DIVS B0, B14{{.*}}encoding: [0x1e,0x58]
; ENC-NEXT: DIVS B15, B1{{.*}}encoding: [0xf1,0x59]
; ENC-NEXT: DIVU A3, A2{{.*}}encoding: [0x62,0x5a]
; ENC-NEXT: DIVU B6, B4{{.*}}encoding: [0xd4,0x5a]
; ENC-NEXT: DIVU A6, A7{{.*}}encoding: [0xc7,0x5a]
; ENC-NEXT: DIVU B8, B9{{.*}}encoding: [0x19,0x5b]
; ENC-NEXT: DIVU A0, A14{{.*}}encoding: [0x0e,0x5a]
; ENC-NEXT: DIVU B0, B14{{.*}}encoding: [0x1e,0x5a]
; ENC-NEXT: DIVU B1, B15{{.*}}encoding: [0x3f,0x5a]
; ENC-NEXT: DIVU A1, SP{{.*}}encoding: [0x2f,0x5a]

; DIS:      DIVS A1, A2{{$}}
; DIS-NEXT: DIVS B13, B12{{$}}
; DIS-NEXT: DIVS A4, A5{{$}}
; DIS-NEXT: DIVS B4, B5{{$}}
; DIS-NEXT: DIVS A0, A14{{$}}
; DIS-NEXT: DIVS B0, B14{{$}}
; DIS-NEXT: DIVS B15, B1{{$}}
; DIS-NEXT: DIVU A3, A2{{$}}
; DIS-NEXT: DIVU B6, B4{{$}}
; DIS-NEXT: DIVU A6, A7{{$}}
; DIS-NEXT: DIVU B8, B9{{$}}
; DIS-NEXT: DIVU A0, A14{{$}}
; DIS-NEXT: DIVU B0, B14{{$}}
; DIS-NEXT: DIVU B1, B15{{$}}
; DIS-NEXT: DIVU A1, SP{{$}}

        DIVS A1, A2
        DIVS B13, B12
        divs a4, a5
        DIVS B4, B5
; expected-warning@+1 {{division destination pair includes SP}}
        DIVS A0, A14
; expected-warning@+1 {{division destination pair includes SP}}
        DIVS B0, B14
        DIVS SP, B1
        DIVU A3, A2
        DIVU B6, B4
        DIVU A6, A7
        DIVU B8, B9
; expected-warning@+1 {{division destination pair includes SP}}
        DIVU A0, A14
; expected-warning@+1 {{division destination pair includes SP}}
        DIVU B0, B14
        DIVU B1, SP
        DIVU A1, A15
