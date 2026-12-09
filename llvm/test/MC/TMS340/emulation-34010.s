; RUN: llvm-mc -triple=tms340 -mcpu=tms34010 -show-encoding %s | FileCheck %s --check-prefix=ENC
; RUN: echo 00 01 00 03 | llvm-mc -triple=tms340 -mcpu=tms34010 -disassemble --hex > %t
; RUN: FileCheck %s --check-prefix=DIS < %t
; RUN: llvm-mc -triple=tms340 -mcpu=tms34010 -show-encoding < %t | FileCheck %s --check-prefix=ENC
; RUN: echo EMU 0 | not llvm-mc -triple=tms340 -mcpu=tms34010 2>&1 | FileCheck %s --check-prefix=OPERAND
; RUN: echo IDLE | not llvm-mc -triple=tms340 -mcpu=tms34010 2>&1 | FileCheck %s --check-prefix=CPU
; RUN: echo 01 01 | llvm-mc -triple=tms340 -mcpu=tms34010 -disassemble --hex 2>&1 | FileCheck %s --check-prefix=BAD
; RUN: echo 40 00 | llvm-mc -triple=tms340 -mcpu=tms34010 -disassemble --hex 2>&1 | FileCheck %s --check-prefix=BAD

; OPERAND: error: expected newline
; CPU: error: instruction requires: TMS34020
; BAD-NOT: {{EMU|IDLE}}
; BAD: warning: invalid instruction encoding
; BAD-NOT: {{EMU|IDLE}}

; ENC:      EMU{{.*}}encoding: [0x00,0x01]
; ENC-NEXT: NOP{{.*}}encoding: [0x00,0x03]

; DIS:      EMU{{$}}
; DIS-NEXT: NOP{{$}}

        emu
        NOP
