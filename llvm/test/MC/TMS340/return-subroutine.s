; RUN: llvm-mc -triple=tms340 -mcpu=tms34010 -show-encoding %s | FileCheck %s --check-prefix=ENC
; RUN: echo 60 09 60 09 61 09 70 09 7f 09 3f 09 | llvm-mc -triple=tms340 -mcpu=tms34010 -disassemble --hex > %t
; RUN: FileCheck %s --check-prefix=DIS < %t
; RUN: llvm-mc -triple=tms340 -mcpu=tms34010 -show-encoding < %t | FileCheck %s --check-prefix=ENC

; RUN: llvm-mc -triple=tms340 -mcpu=tms34020 -show-encoding %s | FileCheck %s --check-prefix=ENC
; RUN: echo 60 09 60 09 61 09 70 09 7f 09 3f 09 | llvm-mc -triple=tms340 -mcpu=tms34020 -disassemble --hex > %t
; RUN: FileCheck %s --check-prefix=DIS < %t
; RUN: llvm-mc -triple=tms340 -mcpu=tms34020 -show-encoding < %t | FileCheck %s --check-prefix=ENC

; TI RETS: 00001001011 NNNNN.

; ENC:      RETS 0{{.*}}encoding: [0x60,0x09]
; ENC-NEXT: RETS 0{{.*}}encoding: [0x60,0x09]
; ENC-NEXT: RETS 1{{.*}}encoding: [0x61,0x09]
; ENC-NEXT: RETS 16{{.*}}encoding: [0x70,0x09]
; ENC-NEXT: RETS 31{{.*}}encoding: [0x7f,0x09]
; ENC-NEXT: CALL B15{{.*}}encoding: [0x3f,0x09]

; DIS:      RETS 0{{$}}
; DIS-NEXT: RETS 0{{$}}
; DIS-NEXT: RETS 1{{$}}
; DIS-NEXT: RETS 16{{$}}
; DIS-NEXT: RETS 31{{$}}
; DIS-NEXT: CALL B15{{$}}

        RETS
        RETS 0
        rets 1
        RETS 16
        RETS (30+1)
        CALL B15
