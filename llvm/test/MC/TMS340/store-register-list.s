; RUN: llvm-mc -triple=tms340 -mcpu=tms34010 -show-encoding %s | FileCheck %s --check-prefix=ENC
; RUN: echo 81 09 82 80 92 09 01 90 9f 09 02 80 94 09 ff ff 80 09 00 00 81 09 00 40 | llvm-mc -triple=tms340 -mcpu=tms34010 -disassemble --hex > %t
; RUN: FileCheck %s --check-prefix=DIS < %t
; RUN: llvm-mc -triple=tms340 -mcpu=tms34010 -show-encoding < %t | FileCheck %s --check-prefix=ENC
; RUN: llvm-mc -triple=tms340 -mcpu=tms34010 -show-inst %s | FileCheck %s --check-prefix=MC
; RUN: echo 81 09 82 80 92 09 01 90 9f 09 02 80 94 09 ff ff 80 09 00 00 81 09 00 40 | llvm-mc -triple=tms340 -mcpu=tms34010 -disassemble --hex -show-inst | FileCheck %s --check-prefix=MC

; RUN: llvm-mc -triple=tms340 -mcpu=tms34020 -show-encoding %s | FileCheck %s --check-prefix=ENC
; RUN: echo 81 09 82 80 92 09 01 90 9f 09 02 80 94 09 ff ff 80 09 00 00 81 09 00 40 | llvm-mc -triple=tms340 -mcpu=tms34020 -disassemble --hex > %t
; RUN: FileCheck %s --check-prefix=DIS < %t
; RUN: llvm-mc -triple=tms340 -mcpu=tms34020 -show-encoding < %t | FileCheck %s --check-prefix=ENC
; RUN: llvm-mc -triple=tms340 -mcpu=tms34020 -show-inst %s | FileCheck %s --check-prefix=MC
; RUN: echo 81 09 82 80 92 09 01 90 9f 09 02 80 94 09 ff ff 80 09 00 00 81 09 00 40 | llvm-mc -triple=tms340 -mcpu=tms34020 -disassemble --hex -show-inst | FileCheck %s --check-prefix=MC

; TI MMTM: register 0 is the MSB of the extension word.

; ENC:      MMTM A1, A0, A8, A14{{.*}}encoding: [0x81,0x09,0x82,0x80]
; ENC-NEXT: MMTM B2, B0, B3, B15{{.*}}encoding: [0x92,0x09,0x01,0x90]
; ENC-NEXT: MMTM B15, B0, B14{{.*}}encoding: [0x9f,0x09,0x02,0x80]
; ENC-NEXT: MMTM B4{{.*}}encoding: [0x94,0x09,0xff,0xff]
; ENC-NEXT: MMTM A0, 0{{.*}}encoding: [0x80,0x09,0x00,0x00]
; ENC-NEXT: MMTM A1, 16384{{.*}}encoding: [0x81,0x09,0x00,0x40]

; DIS:      MMTM A1, A0, A8, A14{{$}}
; DIS-NEXT: MMTM B2, B0, B3, B15{{$}}
; DIS-NEXT: MMTM B15, B0, B14{{$}}
; DIS-NEXT: MMTM B4{{$}}
; DIS-NEXT: MMTM A0, 0{{$}}
; DIS-NEXT: MMTM A1, 16384{{$}}

; MC:      MMTM A1, A0, A8, A14{{.*}}<MCInst #{{[0-9]+}} MMTM
; MC-NEXT: <MCOperand Reg:A1>
; MC-NEXT: <MCOperand Reg:A1>
; MC-NEXT: <MCOperand Imm:32898>>
; MC:      MMTM B15, B0, B14{{.*}}<MCInst #{{[0-9]+}} MMTM
; MC-NEXT: <MCOperand Reg:B15>
; MC-NEXT: <MCOperand Reg:B15>
; MC-NEXT: <MCOperand Imm:32770>>

        MMTM A1, A8, A0, A14
        mmtm b2, SP, b3, b0
        MMTM SP, B14, B0
        MMTM B4
        MMTM A0, 0
        MMTM A1, 16384
