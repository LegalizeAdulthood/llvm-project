; RUN: llvm-mc -triple=tms340 -mcpu=tms34020 -show-encoding %s | FileCheck %s --check-prefix=ENC
; RUN: echo 00 01 01 01 1f 01 40 00 | llvm-mc -triple=tms340 -mcpu=tms34020 -disassemble --hex > %t
; RUN: FileCheck %s --check-prefix=DIS < %t
; RUN: llvm-mc -triple=tms340 -mcpu=tms34020 -show-encoding < %t | FileCheck %s --check-prefix=ENC
; RUN: echo EMU -1 | not llvm-mc -triple=tms340 -mcpu=tms34020 2>&1 | FileCheck %s --check-prefix=COUNT
; RUN: echo EMU 32 | not llvm-mc -triple=tms340 -mcpu=tms34020 2>&1 | FileCheck %s --check-prefix=COUNT
; RUN: echo EMU | not llvm-mc -triple=tms340 -mcpu=tms34020 2>&1 | FileCheck %s --check-prefix=MISSING
; RUN: echo IDLE 0 | not llvm-mc -triple=tms340 -mcpu=tms34020 2>&1 | FileCheck %s --check-prefix=OPERAND

; COUNT: error: emulation count must be between 0 and 31
; MISSING: error: unknown token in expression
; OPERAND: error: expected newline

; ENC:      EMU 0{{.*}}encoding: [0x00,0x01]
; ENC-NEXT: EMU 1{{.*}}encoding: [0x01,0x01]
; ENC-NEXT: EMU 31{{.*}}encoding: [0x1f,0x01]
; ENC-NEXT: IDLE{{.*}}encoding: [0x40,0x00]

; DIS:      EMU 0{{$}}
; DIS-NEXT: EMU 1{{$}}
; DIS-NEXT: EMU 31{{$}}
; DIS-NEXT: IDLE{{$}}

        EMU 0
        emu 1
        EMU (16 + 15)
        idle
