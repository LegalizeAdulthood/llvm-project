; RUN: llvm-mc -triple=tms340 -mcpu=tms34010 -show-encoding %s | FileCheck %s --check-prefix=ENC
; RUN: echo 22 6a bc 6b f4 6b 7f 6a | llvm-mc -triple=tms340 -mcpu=tms34010 -disassemble --hex > %t
; RUN: FileCheck %s --check-prefix=DIS < %t
; RUN: llvm-mc -triple=tms340 -mcpu=tms34010 -show-encoding < %t | FileCheck %s --check-prefix=ENC

; RUN: llvm-mc -triple=tms340 -mcpu=tms34020 --defsym=RMO_FOR_TEST=1 -show-encoding %s \
; RUN:   | FileCheck %s --check-prefixes=ENC,ENC20
; RUN: echo 22 6a bc 6b f4 6b 7f 6a 43 7a 37 7a 0f 7a ff 7b \
; RUN:   | llvm-mc -triple=tms340 -mcpu=tms34020 -disassemble --hex > %t
; RUN: FileCheck %s --check-prefixes=DIS,DIS20 < %t
; RUN: llvm-mc -triple=tms340 -mcpu=tms34020 -show-encoding < %t | FileCheck %s --check-prefixes=ENC,ENC20

; RUN: llvm-mc -triple=tms340 -mcpu=tms34020 --defsym=RMO_FOR_TEST=1 -show-inst %s | FileCheck %s --check-prefix=MC
; RUN: echo 22 6a 37 7a | llvm-mc -triple=tms340 -mcpu=tms34020 -disassemble --hex \
; RUN:   -show-inst | FileCheck %s --check-prefix=MC

; RUN: echo RMO A2, A3 | not llvm-mc -triple=tms340 2>&1 | FileCheck %s --check-prefix=CPU-ERROR
; RUN: echo RMO A2, A3 | not llvm-mc -triple=tms340 -mcpu=tms34010 2>&1 | FileCheck %s --check-prefix=CPU-ERROR
; RUN: echo RMO A2, A3 | not llvm-mc -triple=tms340 -mcpu=tms34020 -mattr=-tms34020 2>&1 \
; RUN:   | FileCheck %s --check-prefix=CPU-ERROR
; RUN: echo 43 7a 22 6a | llvm-mc -triple=tms340 -mcpu=tms34010 -disassemble --hex 2>&1 \
; RUN:   | FileCheck %s --check-prefix=UNKNOWN --implicit-check-not=RMO
; RUN: echo 43 7a 22 6a | llvm-mc -triple=tms340 -mcpu=tms34020 -mattr=-tms34020 -disassemble --hex 2>&1 \
; RUN:   | FileCheck %s --check-prefix=UNKNOWN --implicit-check-not=RMO

; CPU-ERROR: error: instruction requires: TMS34020
; UNKNOWN-DAG: warning: invalid instruction encoding
; UNKNOWN-DAG: LMO A1, A2

; MC:      LMO A1, A2{{.*}}<MCInst #{{[0-9]+}} LMOrr
; MC-NEXT: <MCOperand Reg:A2>
; MC-NEXT: <MCOperand Reg:A1>>
; MC:      RMO B1, B7{{.*}}<MCInst #{{[0-9]+}} RMOrr
; MC-NEXT: <MCOperand Reg:B7>
; MC-NEXT: <MCOperand Reg:B1>>

; TI's LMO and RMO opcode diagrams place SSSS R DDDD in the low nine
; bits of the words based at 6A00h and 7A00h, respectively.

; ENC:      LMO A1, A2{{.*}}encoding: [0x22,0x6a]
; ENC-NEXT: LMO B13, B12{{.*}}encoding: [0xbc,0x6b]
; ENC-NEXT: LMO B15, B4{{.*}}encoding: [0xf4,0x6b]
; ENC-NEXT: LMO B3, B15{{.*}}encoding: [0x7f,0x6a]
; ENC20:      RMO A2, A3{{.*}}encoding: [0x43,0x7a]
; ENC20-NEXT: RMO B1, B7{{.*}}encoding: [0x37,0x7a]
; ENC20-NEXT: RMO A0, SP{{.*}}encoding: [0x0f,0x7a]
; ENC20-NEXT: RMO B15, B15{{.*}}encoding: [0xff,0x7b]

; DIS:      LMO A1, A2{{$}}
; DIS-NEXT: LMO B13, B12{{$}}
; DIS-NEXT: LMO B15, B4{{$}}
; DIS-NEXT: LMO B3, B15{{$}}
; DIS20-NEXT: RMO A2, A3{{$}}
; DIS20-NEXT: RMO B1, B7{{$}}
; DIS20-NEXT: RMO A0, SP{{$}}
; DIS20-NEXT: RMO B15, B15{{$}}

        LMO A1, A2
        lmo b13, b12
        LMO SP, B4
        LMO B3, SP

        .ifdef RMO_FOR_TEST
        RMO A2, A3
        RMO B1, B7
        RMO A0, A15
        RMO B15, B15
        .endif
