; RUN: llvm-mc -triple=tms340 -mcpu=tms34020 -show-encoding %s | FileCheck %s --check-prefix=ENC
; RUN: echo f2 08 00 03 | llvm-mc -triple=tms340 -mcpu=tms34020 -disassemble --hex > %t
; RUN: FileCheck %s --check-prefix=DIS < %t
; RUN: llvm-mc -triple=tms340 -mcpu=tms34020 -show-encoding < %t | FileCheck %s --check-prefix=ENC
; RUN: echo CLIP | not llvm-mc -triple=tms340 -mcpu=tms34010 2>&1 | FileCheck %s --check-prefix=CPU
; RUN: echo f2 08 | llvm-mc -triple=tms340 -mcpu=tms34010 -disassemble --hex 2>&1 | FileCheck %s --check-prefix=BAD
; RUN: echo f3 08 | llvm-mc -triple=tms340 -mcpu=tms34020 -disassemble --hex 2>&1 | FileCheck %s --check-prefix=BAD
; RUN: echo CLIP B2 | not llvm-mc -triple=tms340 -mcpu=tms34020 2>&1 | FileCheck %s --check-prefix=OPERAND

; CPU: error: instruction requires: TMS34020
; BAD-NOT: CLIP
; BAD: warning: invalid instruction encoding
; BAD-NOT: CLIP
; OPERAND: error: expected newline

; ENC:      CLIP{{.*}}encoding: [0xf2,0x08]
; ENC-NEXT: NOP{{.*}}encoding: [0x00,0x03]

; DIS:      CLIP{{$}}
; DIS-NEXT: NOP{{$}}

        clip
        NOP
