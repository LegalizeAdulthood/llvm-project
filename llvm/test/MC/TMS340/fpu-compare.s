; RUN: split-file %s %t
; RUN: llvm-mc -triple=tms340 -mcpu=tms34020 -show-encoding %t/named.s | FileCheck %s
; RUN: llvm-mc -triple=tms340 -mcpu=tms34020 -filetype=obj %t/named.s -o %t.named
; RUN: llvm-mc -triple=tms340 -mcpu=tms34020 -filetype=obj %t/raw.s -o %t.raw
; RUN: cmp %t.named %t.raw
; RUN: %python %S/Inputs/print-ti-coff.py --section-hex=.text %t.named | llvm-mc -triple=tms340 -mcpu=tms34020 -disassemble --hex > %t.s
; RUN: llvm-mc -triple=tms340 -mcpu=tms34020 -filetype=obj %t.s -o %t.roundtrip
; RUN: cmp %t.named %t.roundtrip
; RUN: echo CMPF RA5, RB6 | not llvm-mc -triple=tms340 -mcpu=tms34010 2>&1 | FileCheck %s --check-prefix=CPU

; TI handbook pp. 7-57 and 7-93. Compare followed by a host flags read.
; CHECK: CEXEC{{.*}}encoding: [0x0a,0xd8,0xc0,0x0a]
; CHECK-NEXT: CMOVCS{{.*}}encoding: [0x60,0x06,0x01,0x4e,0x0c,0x00]
; CHECK-NEXT: CEXEC{{.*}}encoding: [0x0b,0xd8,0xc0,0x0a]
; CHECK-NEXT: CEXEC{{.*}}encoding: [0x0a,0xd8,0xc0,0x14]
; CHECK-NEXT: CEXEC{{.*}}encoding: [0x0b,0xd8,0x60,0x0b]
; CHECK-NEXT: CEXEC{{.*}}encoding: [0x0b,0xd8,0xc0,0x6a]
; CHECK-NEXT: CMOVCS{{.*}}encoding: [0x60,0x06,0x01,0x4e,0x0c,0x60]
; CHECK-NEXT: CMOVCG{{.*}}encoding: [0x70,0x06,0x00,0x4f,0x0c,0x60]
; CPU: error: instruction requires: TMS34020

;--- raw.s
        CEXEC 0,0xac005,0
        CMOVCS 0x0c4e,0
        CEXEC 1,0xac005,0
        CEXEC 0,0x14c005,0
        CEXEC 1,0xb6005,0
        CEXEC 1,0xac005,3
        CMOVCS 0x0c4e,3
        CMOVCG B0,0x0c4f,3
;--- named.s
        CMPF RA5,RB6
        GETCST
        cmpd ra5,rb6
        CMPF C,RB6
        CMPD RA5,CT
        .coproc 3
        CMPD RA5,RB6
        getcst
        MOVF STATUS,B0
