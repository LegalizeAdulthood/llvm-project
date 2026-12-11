; RUN: split-file %s %t
; RUN: llvm-mc -triple=tms340 -mcpu=tms34020 -show-encoding %t/named.s | FileCheck %s
; RUN: llvm-mc -triple=tms340 -mcpu=tms34020 -filetype=obj %t/named.s -o %t.named
; RUN: llvm-mc -triple=tms340 -mcpu=tms34020 -filetype=obj %t/raw.s -o %t.raw
; RUN: cmp %t.named %t.raw
; RUN: %python %S/Inputs/print-ti-coff.py --section-hex=.text %t.named | llvm-mc -triple=tms340 -mcpu=tms34020 -disassemble --hex > %t.s
; RUN: llvm-mc -triple=tms340 -mcpu=tms34020 -filetype=obj %t.s -o %t.roundtrip
; RUN: cmp %t.named %t.roundtrip
; RUN: echo MOVD *A5+, RA7 | not llvm-mc -triple=tms340 -mcpu=tms34010 2>&1 | FileCheck %s --check-prefix=CPU

; The handbook examples on pp. 7-125 and 7-131 use constant counts.
; A register count still names a register holding the number of words.
; CHECK: CMOVMC{{.*}}encoding: [0x82,0x06,0x85,0x8d,0x07,0x00]
; CHECK-NEXT: CMOVMC{{.*}}encoding: [0x88,0x06,0x85,0x8d,0x17,0x00]
; CHECK-NEXT: CMOVMC{{.*}}encoding: [0x24,0x08,0x85,0x8d,0x17,0x00]
; CHECK-NEXT: CMOVCM{{.*}}encoding: [0xa5,0x06,0x82,0x8f,0x07,0x00]
; CHECK-NEXT: CMOVCM{{.*}}encoding: [0xc5,0x06,0x84,0x8f,0x17,0x00]
; CHECK-NEXT: CMOVMC{{.*}}encoding: [0x80,0x06,0x95,0x8d,0x07,0x00]
; CHECK-NEXT: CMOVCM{{.*}}encoding: [0xa5,0x06,0x80,0x8f,0x17,0x00]
; CHECK-NEXT: CMOVMC{{.*}}encoding: [0xf7,0x06,0x95,0x8d,0x07,0x60]
; CHECK-NEXT: CMOVCM{{.*}}encoding: [0xb5,0x06,0x82,0x8f,0x07,0x60]
; CPU: error: instruction requires: TMS34020

;--- raw.s
        CMOVMC *A5+,1,1,0x078d,0
        CMOVMC *A5+,4,1,0x178d,0
        CMOVMC -*A5,2,1,0x178d,0
        CMOVCM *A5+,1,1,0x078f,0
        CMOVCM -*A5,2,1,0x178f,0
        CMOVMC *B5+,16,1,0x078d,0
        CMOVCM *A5+,16,1,0x178f,0
        CMOVMC *B5+,B7,1,0x078d,3
        CMOVCM *B5+,1,1,0x078f,3
;--- named.s
        MOVD *A5+,RA7
        MOVD *A5+,RB7,4
        MOVD -*A5,RB7,2
        MOVD RA7,*A5+
        MOVD RB7,-*A5,2
        MOVD *B5+,RA7,16
        MOVD RB7,*A5+,16
        .coproc 3
        movd *b5+,ra7,b7
        MOVD RA7,*B5+,1
