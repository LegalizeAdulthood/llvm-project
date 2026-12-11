; RUN: split-file %s %t
; RUN: llvm-mc -triple=tms340 -mcpu=tms34020 -show-encoding %t/named.s | FileCheck %s --check-prefix=ENC
; RUN: llvm-mc -triple=tms340 -mcpu=tms34020 -filetype=obj %t/named.s -o %t.named
; RUN: llvm-mc -triple=tms340 -mcpu=tms34020 -filetype=obj %t/raw.s -o %t.raw
; RUN: cmp %t.named %t.raw
; RUN: %python %S/Inputs/print-ti-coff.py --section-hex=.text %t.named | llvm-mc -triple=tms340 -mcpu=tms34020 -disassemble --hex > %t.s
; RUN: llvm-mc -triple=tms340 -mcpu=tms34020 -filetype=obj %t.s -o %t.roundtrip
; RUN: cmp %t.named %t.roundtrip
; RUN: echo ADDF RA5, RB6, RB7 | not llvm-mc -triple=tms340 -mcpu=tms34010 2>&1 | FileCheck %s --check-prefix=CPU

; Encodings cross-checked against TI GSPA 5.01 and handbook p. 7-24.
; ENC: CEXEC 0, 710401, 0{{.*}}encoding: [0x02,0xd8,0xd7,0x0a]
; ENC-NEXT: CEXEC 0, 710401, 0{{.*}}encoding: [0x02,0xd8,0xd7,0x0a]
; ENC-NEXT: CEXEC 0, 1362689, 0{{.*}}encoding: [0x02,0xd8,0xcb,0x14]
; ENC-NEXT: CEXEC 0, 748033, 0{{.*}}encoding: [0x02,0xd8,0x6a,0x0b]
; ENC-NEXT: CEXEC 0, 1531905, 0{{.*}}encoding: [0x02,0xd8,0x60,0x17]
; ENC-NEXT: CEXEC 0, 257, 3{{.*}}encoding: [0x02,0xd8,0x01,0x60]
; CPU: error: instruction requires: TMS34020

;--- raw.s
        CEXEC 0,0x0ad701,0
        CEXEC 0,0x0ad701,0
        CEXEC 0,0x14cb01,0
        CEXEC 0,0x0b6a01,0
        CEXEC 0,0x176001,0
        CEXEC 0,0x000101,3
;--- named.s
        ADDF RA5,RB6,RB7
        addf rb6,ra5,rb7
        ADDF C,RB6,CT
        ADDF RA5,CT,C
        ADDF CT,CT,RA0
        .coproc 3
        ADDF RA0,RB0,RA1
