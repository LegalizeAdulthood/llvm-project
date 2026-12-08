; RUN: llvm-mc -triple=tms340 -mcpu=tms34010 -show-encoding %s | FileCheck %s --check-prefix=ENC
; RUN: echo 22 5c bc 5d 85 5c 95 5c 0e 5c f1 5d 62 5e d4 5e c7 5e 19 5f 1e 5e 3f 5e 2f 5e \
; RUN:   | llvm-mc -triple=tms340 -mcpu=tms34010 -disassemble --hex > %t
; RUN: FileCheck %s --check-prefix=DIS < %t
; RUN: llvm-mc -triple=tms340 -mcpu=tms34010 -show-encoding < %t | FileCheck %s --check-prefix=ENC

; RUN: llvm-mc -triple=tms340 -mcpu=tms34020 -show-encoding %s | FileCheck %s --check-prefix=ENC
; RUN: echo 22 5c bc 5d 85 5c 95 5c 0e 5c f1 5d 62 5e d4 5e c7 5e 19 5f 1e 5e 3f 5e 2f 5e \
; RUN:   | llvm-mc -triple=tms340 -mcpu=tms34020 -disassemble --hex > %t
; RUN: FileCheck %s --check-prefix=DIS < %t
; RUN: llvm-mc -triple=tms340 -mcpu=tms34020 -show-encoding < %t | FileCheck %s --check-prefix=ENC

; RUN: llvm-mc -triple=tms340 -show-inst %s | FileCheck %s --check-prefix=MC
; RUN: echo 22 5c 19 5f | llvm-mc -triple=tms340 -disassemble --hex \
; RUN:   -show-inst | FileCheck %s --check-prefix=MC

; MC:      <MCInst #{{[0-9]+}} MPYSrr
; MC-NEXT: <MCOperand Reg:A2>
; MC-NEXT: <MCOperand Reg:A2>
; MC-NEXT: <MCOperand Reg:A1>>
; MC:      MPYU B8, B9{{.*}}<MCInst #{{[0-9]+}} MPYUrr
; MC-NEXT: <MCOperand Reg:B9>
; MC-NEXT: <MCOperand Reg:B9>
; MC-NEXT: <MCOperand Reg:B8>>

; TI TMS34010 User's Guide, pp. 12-164 and 12-166, and TMS34020
; User's Guide, pp. 13-172 and 13-175. The opcode words start at
; 5C00h (MPYS) or 5E00h (MPYU), followed by SSSS R DDDD.
; An even destination selects a pair. A14 and B14 still encode, but
; the implicit second write in those cases overwrites SP.

; ENC:      MPYS A1, A2{{.*}}encoding: [0x22,0x5c]
; ENC-NEXT: MPYS B13, B12{{.*}}encoding: [0xbc,0x5d]
; ENC-NEXT: MPYS A4, A5{{.*}}encoding: [0x85,0x5c]
; ENC-NEXT: MPYS B4, B5{{.*}}encoding: [0x95,0x5c]
; ENC-NEXT: MPYS A0, A14{{.*}}encoding: [0x0e,0x5c]
; ENC-NEXT: MPYS B15, B1{{.*}}encoding: [0xf1,0x5d]
; ENC-NEXT: MPYU A3, A2{{.*}}encoding: [0x62,0x5e]
; ENC-NEXT: MPYU B6, B4{{.*}}encoding: [0xd4,0x5e]
; ENC-NEXT: MPYU A6, A7{{.*}}encoding: [0xc7,0x5e]
; ENC-NEXT: MPYU B8, B9{{.*}}encoding: [0x19,0x5f]
; ENC-NEXT: MPYU B0, B14{{.*}}encoding: [0x1e,0x5e]
; ENC-NEXT: MPYU B1, B15{{.*}}encoding: [0x3f,0x5e]
; ENC-NEXT: MPYU A1, SP{{.*}}encoding: [0x2f,0x5e]

; DIS:      MPYS A1, A2{{$}}
; DIS-NEXT: MPYS B13, B12{{$}}
; DIS-NEXT: MPYS A4, A5{{$}}
; DIS-NEXT: MPYS B4, B5{{$}}
; DIS-NEXT: MPYS A0, A14{{$}}
; DIS-NEXT: MPYS B15, B1{{$}}
; DIS-NEXT: MPYU A3, A2{{$}}
; DIS-NEXT: MPYU B6, B4{{$}}
; DIS-NEXT: MPYU A6, A7{{$}}
; DIS-NEXT: MPYU B8, B9{{$}}
; DIS-NEXT: MPYU B0, B14{{$}}
; DIS-NEXT: MPYU B1, B15{{$}}
; DIS-NEXT: MPYU A1, SP{{$}}

        MPYS A1, A2
        MPYS B13, B12
        mpys a4, a5
        MPYS B4, B5
        MPYS A0, A14
        MPYS SP, B1
        MPYU A3, A2
        MPYU B6, B4
        MPYU A6, A7
        MPYU B8, B9
        MPYU B0, B14
        MPYU B1, SP
        MPYU A1, A15
