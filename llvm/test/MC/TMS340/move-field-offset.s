; RUN: llvm-mc -triple=tms340 -mcpu=tms34010 -show-encoding %s | FileCheck %s --check-prefix=ENC
; RUN: echo 22 b0 00 80 bc b3 ff 7f 85 b4 00 00 f7 b7 ff ff 22 80 22 ac 18 00 | llvm-mc -triple=tms340 -mcpu=tms34010 -disassemble --hex > %t
; RUN: FileCheck %s --check-prefix=DIS < %t
; RUN: llvm-mc -triple=tms340 -mcpu=tms34010 -show-encoding < %t | FileCheck %s --check-prefix=ENC

; RUN: llvm-mc -triple=tms340 -mcpu=tms34020 -show-encoding %s | FileCheck %s --check-prefix=ENC
; RUN: echo 22 b0 00 80 bc b3 ff 7f 85 b4 00 00 f7 b7 ff ff 22 80 22 ac 18 00 | llvm-mc -triple=tms340 -mcpu=tms34020 -disassemble --hex > %t
; RUN: FileCheck %s --check-prefix=DIS < %t
; RUN: llvm-mc -triple=tms340 -mcpu=tms34020 -show-encoding < %t | FileCheck %s --check-prefix=ENC

; TI TMS34010 User's Guide, pp. 12-132 and 12-147, and
; TMS34020 User's Guide, pp. 13-160 and 13-162.

; ENC:      MOVE A1, *A2(-32768), 0{{.*}}encoding: [0x22,0xb0,0x00,0x80]
; ENC-NEXT: MOVE B13, *B12(32767), 1{{.*}}encoding: [0xbc,0xb3,0xff,0x7f]
; ENC-NEXT: MOVE *A4(0), A5, 0{{.*}}encoding: [0x85,0xb4,0x00,0x00]
; ENC-NEXT: MOVE *B15(-1), B7, 1{{.*}}encoding: [0xf7,0xb7,0xff,0xff]
; ENC-NEXT: MOVE A1, *A2, 0{{.*}}encoding: [0x22,0x80]
; ENC-NEXT: MOVB A1, *A2(24){{.*}}encoding: [0x22,0xac,0x18,0x00]

; DIS:      MOVE A1, *A2(-32768), 0{{$}}
; DIS-NEXT: MOVE B13, *B12(32767), 1{{$}}
; DIS-NEXT: MOVE *A4(0), A5, 0{{$}}
; DIS-NEXT: MOVE *B15(-1), B7, 1{{$}}
; DIS-NEXT: MOVE A1, *A2, 0{{$}}
; DIS-NEXT: MOVB A1, *A2(24){{$}}

        MOVE A1, *A2(-32768)
        MOVE B13, *B12(32767), 1
        MOVE *A4(0), A5
        MOVE *SP(10-11), B7, 1
        MOVE A1, *A2
        MOVB A1, *A2(24)
