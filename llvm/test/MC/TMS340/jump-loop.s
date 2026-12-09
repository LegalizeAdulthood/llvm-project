; RUN: llvm-mc -triple=tms340 -mcpu=tms34010 -show-encoding %s | FileCheck %s --check-prefix=ENC
; RUN: echo 81 0d fe ff bc 0d ff 7f cf 0d 00 80 e2 3b f3 3f 05 38 05 3c 3f 3c | llvm-mc -triple=tms340 -mcpu=tms34010 -disassemble --hex > %t
; RUN: FileCheck %s --check-prefix=DIS < %t
; RUN: llvm-mc -triple=tms340 -mcpu=tms34010 -show-encoding < %t | FileCheck %s --check-prefix=ENC
; RUN: llvm-mc -triple=tms340 -mcpu=tms34010 -show-inst %s | FileCheck %s --check-prefix=MC
; RUN: echo 81 0d fe ff bc 0d ff 7f cf 0d 00 80 e2 3b f3 3f 05 38 05 3c 3f 3c | llvm-mc -triple=tms340 -mcpu=tms34010 -disassemble --hex -show-inst | FileCheck %s --check-prefix=MC

; RUN: llvm-mc -triple=tms340 -mcpu=tms34020 -show-encoding %s | FileCheck %s --check-prefix=ENC
; RUN: echo 81 0d fe ff bc 0d ff 7f cf 0d 00 80 e2 3b f3 3f 05 38 05 3c 3f 3c | llvm-mc -triple=tms340 -mcpu=tms34020 -disassemble --hex > %t
; RUN: FileCheck %s --check-prefix=DIS < %t
; RUN: llvm-mc -triple=tms340 -mcpu=tms34020 -show-encoding < %t | FileCheck %s --check-prefix=ENC
; RUN: llvm-mc -triple=tms340 -mcpu=tms34020 -show-inst %s | FileCheck %s --check-prefix=MC
; RUN: echo 81 0d fe ff bc 0d ff 7f cf 0d 00 80 e2 3b f3 3f 05 38 05 3c 3f 3c | llvm-mc -triple=tms340 -mcpu=tms34020 -disassemble --hex -show-inst | FileCheck %s --check-prefix=MC

; Independent branch words from the TI DSJ instruction entries.

; ENC:      DSJ A1, ${{.*}}encoding: [0x81,0x0d,0xfe,0xff]
; ENC-NEXT: DSJEQ B12, $+524304{{.*}}encoding: [0xbc,0x0d,0xff,0x7f]
; ENC-NEXT: DSJNE SP, $-524256{{.*}}encoding: [0xcf,0x0d,0x00,0x80]
; ENC-NEXT: DSJS A2, $+512{{.*}}encoding: [0xe2,0x3b]
; ENC-NEXT: DSJS B3, $-480{{.*}}encoding: [0xf3,0x3f]
; ENC-NEXT: DSJS A5, $+16{{.*}}encoding: [0x05,0x38]
; ENC-NEXT: DSJS A5, $+16, B{{.*}}encoding: [0x05,0x3c]
; ENC-NEXT: DSJS B15, ${{.*}}encoding: [0x3f,0x3c]

; DIS:      DSJ A1, ${{$}}
; DIS-NEXT: DSJEQ B12, $+524304{{$}}
; DIS-NEXT: DSJNE SP, $-524256{{$}}
; DIS-NEXT: DSJS A2, $+512{{$}}
; DIS-NEXT: DSJS B3, $-480{{$}}
; DIS-NEXT: DSJS A5, $+16{{$}}
; DIS-NEXT: DSJS A5, $+16, B{{$}}
; DIS-NEXT: DSJS B15, ${{$}}

; MC:      DSJ A1, ${{.*}}<MCInst #{{[0-9]+}} DSJ
; MC-NEXT: <MCOperand Reg:A1>
; MC-NEXT: <MCOperand Reg:A1>
; MC-NEXT: <MCOperand Imm:-2>>
; MC:      DSJS B3, $-480{{.*}}<MCInst #{{[0-9]+}} DSJS
; MC-NEXT: <MCOperand Reg:B3>
; MC-NEXT: <MCOperand Reg:B3>
; MC-NEXT: <MCOperand Imm:-31>>

        DSJ A1, $
        DSJEQ B12, $+524304
        DSJNE SP, $-524256
        DSJS A2, $+512
        DSJS B3, $-480
        DSJS A5, $+16
        DSJS A5, $+16, B
        DSJS B15, $
