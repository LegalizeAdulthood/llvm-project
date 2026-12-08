; RUN: llvm-mc -triple=tms340 -mcpu=tms34010 -show-encoding %s | FileCheck %s --check-prefix=ENC
; RUN: echo 22 80 22 80 bc 83 f4 81 43 84 43 84 37 86 0f 84 85 88 85 88 19 8b 7f 88 e0 8b ce 4f 22 8c | llvm-mc -triple=tms340 -mcpu=tms34010 -disassemble --hex > %t
; RUN: FileCheck %s --check-prefix=DIS < %t
; RUN: llvm-mc -triple=tms340 -mcpu=tms34010 -show-encoding < %t | FileCheck %s --check-prefix=ENC

; RUN: llvm-mc -triple=tms340 -mcpu=tms34020 -show-encoding %s | FileCheck %s --check-prefix=ENC
; RUN: echo 22 80 22 80 bc 83 f4 81 43 84 43 84 37 86 0f 84 85 88 85 88 19 8b 7f 88 e0 8b ce 4f 22 8c | llvm-mc -triple=tms340 -mcpu=tms34020 -disassemble --hex > %t
; RUN: FileCheck %s --check-prefix=DIS < %t
; RUN: llvm-mc -triple=tms340 -mcpu=tms34020 -show-encoding < %t | FileCheck %s --check-prefix=ENC

; TI TMS34010 User's Guide, pp. 12-127, 12-135 and 12-137, and
; TMS34020 User's Guide, pp. 13-159 and 13-160.
; The selector is bit 9. Both registers share the file bit at bit 4.

; ENC:      MOVE A1, *A2, 0{{.*}}encoding: [0x22,0x80]
; ENC-NEXT: MOVE A1, *A2, 0{{.*}}encoding: [0x22,0x80]
; ENC-NEXT: MOVE B13, *B12, 1{{.*}}encoding: [0xbc,0x83]
; ENC-NEXT: MOVE B15, *B4, 0{{.*}}encoding: [0xf4,0x81]
; ENC-NEXT: MOVE *A2, A3, 0{{.*}}encoding: [0x43,0x84]
; ENC-NEXT: MOVE *A2, A3, 0{{.*}}encoding: [0x43,0x84]
; ENC-NEXT: MOVE *B1, B7, 1{{.*}}encoding: [0x37,0x86]
; ENC-NEXT: MOVE *A0, SP, 0{{.*}}encoding: [0x0f,0x84]
; ENC-NEXT: MOVE *A4, *A5, 0{{.*}}encoding: [0x85,0x88]
; ENC-NEXT: MOVE *A4, *A5, 0{{.*}}encoding: [0x85,0x88]
; ENC-NEXT: MOVE *B8, *B9, 1{{.*}}encoding: [0x19,0x8b]
; ENC-NEXT: MOVE *B3, *B15, 0{{.*}}encoding: [0x7f,0x88]
; ENC-NEXT: MOVE *SP, *A0, 1{{.*}}encoding: [0xe0,0x8b]
; ENC-NEXT: MOVE A14, B14{{.*}}encoding: [0xce,0x4f]
; ENC-NEXT: MOVB A1, *A2{{.*}}encoding: [0x22,0x8c]

; DIS:      MOVE A1, *A2, 0{{$}}
; DIS-NEXT: MOVE A1, *A2, 0{{$}}
; DIS-NEXT: MOVE B13, *B12, 1{{$}}
; DIS-NEXT: MOVE B15, *B4, 0{{$}}
; DIS-NEXT: MOVE *A2, A3, 0{{$}}
; DIS-NEXT: MOVE *A2, A3, 0{{$}}
; DIS-NEXT: MOVE *B1, B7, 1{{$}}
; DIS-NEXT: MOVE *A0, SP, 0{{$}}
; DIS-NEXT: MOVE *A4, *A5, 0{{$}}
; DIS-NEXT: MOVE *A4, *A5, 0{{$}}
; DIS-NEXT: MOVE *B8, *B9, 1{{$}}
; DIS-NEXT: MOVE *B3, *B15, 0{{$}}
; DIS-NEXT: MOVE *SP, *A0, 1{{$}}
; DIS-NEXT: MOVE A14, B14{{$}}
; DIS-NEXT: MOVB A1, *A2{{$}}

        MOVE A1, *A2
        MOVE A1, *A2, 0
        move b13, *b12, (2-1)
        MOVE SP, *B4
        MOVE *A2, A3
        MOVE *A2, A3, 0
        MOVE *B1, B7, 1
        MOVE *A0, A15, 0
        MOVE *A4, *A5
        MOVE *A4, *A5, 0
        MOVE *B8, *B9, 1
        MOVE *B3, *SP, 0
        MOVE *A15, *A0, 1
        MOVE A14, B14
        MOVB A1, *A2
