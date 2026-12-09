; RUN: llvm-mc -triple=tms340 -mcpu=tms34010 -show-encoding %s | FileCheck %s --check-prefix=ENC
; RUN: echo 01 f2 d0 f3 fe f3 01 f4 e0 f5 7f f4 | llvm-mc -triple=tms340 -mcpu=tms34010 -disassemble --hex > %t
; RUN: FileCheck %s --check-prefix=DIS < %t
; RUN: llvm-mc -triple=tms340 -mcpu=tms34010 -show-encoding < %t | FileCheck %s --check-prefix=ENC
; RUN: llvm-mc -triple=tms340 -mcpu=tms34010 -show-inst %s | FileCheck %s --check-prefix=MC
; RUN: echo 01 f2 d0 f3 fe f3 01 f4 e0 f5 7f f4 | llvm-mc -triple=tms340 -mcpu=tms34010 -disassemble --hex -show-inst | FileCheck %s --check-prefix=MC

; RUN: llvm-mc -triple=tms340 -mcpu=tms34020 -show-encoding %s | FileCheck %s --check-prefix=ENC
; RUN: echo 01 f2 d0 f3 fe f3 01 f4 e0 f5 7f f4 | llvm-mc -triple=tms340 -mcpu=tms34020 -disassemble --hex > %t
; RUN: FileCheck %s --check-prefix=DIS < %t
; RUN: llvm-mc -triple=tms340 -mcpu=tms34020 -show-encoding < %t | FileCheck %s --check-prefix=ENC
; RUN: llvm-mc -triple=tms340 -mcpu=tms34020 -show-inst %s | FileCheck %s --check-prefix=MC
; RUN: echo 01 f2 d0 f3 fe f3 01 f4 e0 f5 7f f4 | llvm-mc -triple=tms340 -mcpu=tms34020 -disassemble --hex -show-inst | FileCheck %s --check-prefix=MC

; ENC:      PIXT *A0.XY, A1{{.*}}encoding: [0x01,0xf2]
; ENC-NEXT: PIXT *B14.XY, B0{{.*}}encoding: [0xd0,0xf3]
; ENC-NEXT: PIXT *B15.XY, B14{{.*}}encoding: [0xfe,0xf3]
; ENC-NEXT: PIXT *A0.XY, *A1.XY{{.*}}encoding: [0x01,0xf4]
; ENC-NEXT: PIXT *SP.XY, *A0.XY{{.*}}encoding: [0xe0,0xf5]
; ENC-NEXT: PIXT *B3.XY, *B15.XY{{.*}}encoding: [0x7f,0xf4]

; DIS:      PIXT *A0.XY, A1{{$}}
; DIS-NEXT: PIXT *B14.XY, B0{{$}}
; DIS-NEXT: PIXT *B15.XY, B14{{$}}
; DIS-NEXT: PIXT *A0.XY, *A1.XY{{$}}
; DIS-NEXT: PIXT *SP.XY, *A0.XY{{$}}
; DIS-NEXT: PIXT *B3.XY, *B15.XY{{$}}

; MC: PIXT *B15.XY, B14{{.*}}<MCInst #{{[0-9]+}} PIXTxyr
; MC-NEXT: <MCOperand Reg:B14>
; MC-NEXT: <MCOperand Reg:B15>>
; MC: PIXT *B3.XY, *B15.XY{{.*}}<MCInst #{{[0-9]+}} PIXTxyxy
; MC-NEXT: <MCOperand Reg:B15>
; MC-NEXT: <MCOperand Reg:B3>>

        pixt *a0.xy,A1
        PIXT *B14.XY,B0
        PIXT *SP.XY,B14
        PIXT *A0.XY,*A1.XY
        PIXT *A15.XY,*A0.XY
        PIXT *B3.XY,*SP.XY
