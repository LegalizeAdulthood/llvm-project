; RUN: llvm-mc -triple=tms340 -mcpu=tms34010 -show-encoding %s | FileCheck %s --check-prefix=ENC
; RUN: echo a1 09 01 41 b2 09 09 80 bf 09 01 40 b4 09 ff ff a0 09 00 00 a1 09 02 00 81 09 82 80 | llvm-mc -triple=tms340 -mcpu=tms34010 -disassemble --hex > %t
; RUN: FileCheck %s --check-prefix=DIS < %t
; RUN: llvm-mc -triple=tms340 -mcpu=tms34010 -show-encoding < %t | FileCheck %s --check-prefix=ENC
; RUN: llvm-mc -triple=tms340 -mcpu=tms34010 -show-inst %s | FileCheck %s --check-prefix=MC
; RUN: echo a1 09 01 41 b2 09 09 80 bf 09 01 40 b4 09 ff ff a0 09 00 00 a1 09 02 00 81 09 82 80 | llvm-mc -triple=tms340 -mcpu=tms34010 -disassemble --hex -show-inst | FileCheck %s --check-prefix=MC

; RUN: llvm-mc -triple=tms340 -mcpu=tms34020 -show-encoding %s | FileCheck %s --check-prefix=ENC
; RUN: echo a1 09 01 41 b2 09 09 80 bf 09 01 40 b4 09 ff ff a0 09 00 00 a1 09 02 00 81 09 82 80 | llvm-mc -triple=tms340 -mcpu=tms34020 -disassemble --hex > %t
; RUN: FileCheck %s --check-prefix=DIS < %t
; RUN: llvm-mc -triple=tms340 -mcpu=tms34020 -show-encoding < %t | FileCheck %s --check-prefix=ENC
; RUN: llvm-mc -triple=tms340 -mcpu=tms34020 -show-inst %s | FileCheck %s --check-prefix=MC
; RUN: echo a1 09 01 41 b2 09 09 80 bf 09 01 40 b4 09 ff ff a0 09 00 00 a1 09 02 00 81 09 82 80 | llvm-mc -triple=tms340 -mcpu=tms34020 -disassemble --hex -show-inst | FileCheck %s --check-prefix=MC

; TI MMFM: register 0 is the LSB of the extension word.

; ENC:      MMFM A1, A0, A8, A14{{.*}}encoding: [0xa1,0x09,0x01,0x41]
; ENC-NEXT: MMFM B2, B0, B3, B15{{.*}}encoding: [0xb2,0x09,0x09,0x80]
; ENC-NEXT: MMFM B15, B0, B14{{.*}}encoding: [0xbf,0x09,0x01,0x40]
; ENC-NEXT: MMFM B4{{.*}}encoding: [0xb4,0x09,0xff,0xff]
; ENC-NEXT: MMFM A0, 0{{.*}}encoding: [0xa0,0x09,0x00,0x00]
; ENC-NEXT: MMFM A1, 2{{.*}}encoding: [0xa1,0x09,0x02,0x00]
; ENC-NEXT: MMTM A1, A0, A8, A14{{.*}}encoding: [0x81,0x09,0x82,0x80]

; DIS:      MMFM A1, A0, A8, A14{{$}}
; DIS-NEXT: MMFM B2, B0, B3, B15{{$}}
; DIS-NEXT: MMFM B15, B0, B14{{$}}
; DIS-NEXT: MMFM B4{{$}}
; DIS-NEXT: MMFM A0, 0{{$}}
; DIS-NEXT: MMFM A1, 2{{$}}
; DIS-NEXT: MMTM A1, A0, A8, A14{{$}}

; MC:      MMFM A1, A0, A8, A14{{.*}}<MCInst #{{[0-9]+}} MMFM
; MC-NEXT: <MCOperand Reg:A1>
; MC-NEXT: <MCOperand Reg:A1>
; MC-NEXT: <MCOperand Imm:16641>>
; MC:      MMFM B15, B0, B14{{.*}}<MCInst #{{[0-9]+}} MMFM
; MC-NEXT: <MCOperand Reg:B15>
; MC-NEXT: <MCOperand Reg:B15>
; MC-NEXT: <MCOperand Imm:16385>>

        MMFM A1, A8, A0, A14
        mmfm b2, SP, b3, b0
        MMFM SP, B14, B0
        MMFM B4
        MMFM A0, 0
        MMFM A1, 2
        MMTM A1, A0, A8, A14
