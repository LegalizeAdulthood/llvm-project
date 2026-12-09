; RUN: llvm-mc -triple=tms340 -mcpu=tms34010 -show-encoding %s | FileCheck %s --check-prefix=ENC
; RUN: echo 60 03 60 0d 20 03 e0 0d 00 03 | llvm-mc -triple=tms340 -mcpu=tms34010 -disassemble --hex > %t
; RUN: FileCheck %s --check-prefix=DIS < %t
; RUN: llvm-mc -triple=tms340 -mcpu=tms34010 -show-encoding < %t | FileCheck %s --check-prefix=ENC

; RUN: llvm-mc -triple=tms340 -mcpu=tms34020 -show-encoding %s | FileCheck %s --check-prefix=ENC
; RUN: echo 60 03 60 0d 20 03 e0 0d 00 03 | llvm-mc -triple=tms340 -mcpu=tms34020 -disassemble --hex > %t
; RUN: FileCheck %s --check-prefix=DIS < %t
; RUN: llvm-mc -triple=tms340 -mcpu=tms34020 -show-encoding < %t | FileCheck %s --check-prefix=ENC

; TI processor manuals: each mnemonic occupies one exact 16-bit word.

; ENC:      DINT{{.*}}encoding: [0x60,0x03]
; ENC-NEXT: EINT{{.*}}encoding: [0x60,0x0d]
; ENC-NEXT: CLRC{{.*}}encoding: [0x20,0x03]
; ENC-NEXT: SETC{{.*}}encoding: [0xe0,0x0d]
; ENC-NEXT: NOP{{.*}}encoding: [0x00,0x03]

; DIS:      DINT{{$}}
; DIS-NEXT: EINT{{$}}
; DIS-NEXT: CLRC{{$}}
; DIS-NEXT: SETC{{$}}
; DIS-NEXT: NOP{{$}}

        dint
        EINT
        CLRC
        setc
        NOP
