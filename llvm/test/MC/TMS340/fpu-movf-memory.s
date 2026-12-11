; RUN: split-file %s %t
; RUN: llvm-mc -triple=tms340 -mcpu=tms34020 -show-encoding %t/named.s | FileCheck %s
; RUN: llvm-mc -triple=tms340 -mcpu=tms34020 -filetype=obj %t/named.s -o %t.named
; RUN: llvm-mc -triple=tms340 -mcpu=tms34020 -filetype=obj %t/raw.s -o %t.raw
; RUN: cmp %t.named %t.raw
; RUN: %python %S/Inputs/print-ti-coff.py --section-hex=.text %t.named | llvm-mc -triple=tms340 -mcpu=tms34020 -disassemble --hex > %t.s
; RUN: llvm-mc -triple=tms340 -mcpu=tms34020 -filetype=obj %t.s -o %t.roundtrip
; RUN: cmp %t.named %t.roundtrip
; RUN: echo MOVF *A5+, RA7 | not llvm-mc -triple=tms340 -mcpu=tms34010 2>&1 | FileCheck %s --check-prefix=CPU

; TI handbook pp. 7-122 to 7-131, including the predecrement load
; example on p. 7-127.
; CHECK: CMOVMC{{.*}}encoding: [0x81,0x06,0x05,0x8d,0x07,0x00]
; CHECK-NEXT: CMOVMC{{.*}}encoding: [0x24,0x08,0x05,0x8d,0x17,0x00]
; CHECK-NEXT: CMOVCM{{.*}}encoding: [0xa5,0x06,0x01,0x8f,0x07,0x00]
; CHECK-NEXT: CMOVCM{{.*}}encoding: [0xc5,0x06,0x02,0x8f,0x17,0x00]
; CHECK-NEXT: CMOVMC{{.*}}encoding: [0x80,0x06,0x15,0x8d,0x07,0x00]
; CHECK-NEXT: CMOVCM{{.*}}encoding: [0xa5,0x06,0x00,0x8f,0x17,0x00]
; CHECK-NEXT: CMOVMC{{.*}}encoding: [0xf7,0x06,0x05,0x8d,0x07,0x00]
; CHECK-NEXT: CMOVMC{{.*}}encoding: [0xe7,0x06,0x15,0x8d,0x07,0x60]
; CHECK-NEXT: CMOVCM{{.*}}encoding: [0xc5,0x06,0x02,0x8f,0x17,0x60]
; CPU: error: instruction requires: TMS34020

;--- raw.s
        CMOVMC *A5+,1,0,0x078d,0
        CMOVMC -*A5,4,0,0x178d,0
        CMOVCM *A5+,1,0,0x078f,0
        CMOVCM -*A5,2,0,0x178f,0
        CMOVMC *B5+,32,0,0x078d,0
        CMOVCM *A5+,32,0,0x178f,0
        CMOVMC *A5+,B7,0,0x078d,0
        CMOVMC *B5+,A7,0,0x078d,3
        CMOVCM -*A5,2,0,0x178f,3
;--- named.s
        MOVF *A5+,RA7
        MOVF -*A5,RB7,4
        MOVF RA7,*A5+
        MOVF RB7,-*A5,2
        MOVF *B5+,RA7,32
        MOVF RB7,*A5+,32
        MOVF *A5+,RA7,B7
        .coproc 3
        movf *b5+,ra7,a7
        MOVF RB7,-*A5,2
