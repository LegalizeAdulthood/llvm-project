; RUN: split-file %s %t
; RUN: llvm-mc -triple=tms340 -mcpu=tms34020 -show-encoding %t/named.s | FileCheck %s
; RUN: llvm-mc -triple=tms340 -mcpu=tms34020 -filetype=obj %t/named.s -o %t.named
; RUN: llvm-mc -triple=tms340 -mcpu=tms34020 -filetype=obj %t/raw.s -o %t.raw
; RUN: cmp %t.named %t.raw
; RUN: %python %S/Inputs/print-ti-coff.py --section-hex=.text %t.named | llvm-mc -triple=tms340 -mcpu=tms34020 -disassemble --hex > %t.s
; RUN: llvm-mc -triple=tms340 -mcpu=tms34020 -filetype=obj %t.s -o %t.roundtrip
; RUN: cmp %t.named %t.roundtrip
; RUN: echo MOVF A0, RA0 | not llvm-mc -triple=tms340 -mcpu=tms34010 2>&1 | FileCheck %s --check-prefix=CPU

; TI handbook, Table 4-3 and pp. 7-118 and 7-120.
; The sequence at ID 3 loads both ADD operands and reads back the result.
; CHECK: CMOVGC A5, 1357, 0{{.*}}encoding: [0x25,0x06,0x00,0x4d,0x05,0x00]
; CHECK-NEXT: CMOVGC A0, 6477, 0{{.*}}encoding: [0x20,0x06,0x00,0x4d,0x19,0x00]
; CHECK-NEXT: CMOVCG B7, 5711, 0{{.*}}encoding: [0x77,0x06,0x00,0x4f,0x16,0x00]
; CHECK-NEXT: CMOVCG SP, 6479, 0{{.*}}encoding: [0x6f,0x06,0x00,0x4f,0x19,0x00]
; CHECK-NEXT: CMOVCG B0, 3151, 0{{.*}}encoding: [0x70,0x06,0x00,0x4f,0x0c,0x00]
; CHECK-NEXT: CMOVGC A0, 3405, 0{{.*}}encoding: [0x20,0x06,0x00,0x4d,0x0d,0x00]
; CHECK-NEXT: CMOVGC B7, 2381, 3{{.*}}encoding: [0x37,0x06,0x00,0x4d,0x09,0x60]
; CHECK-NEXT: CMOVGC B7, 1357, 3{{.*}}encoding: [0x37,0x06,0x00,0x4d,0x05,0x60]
; CHECK-NEXT: CMOVGC A0, 5709, 3{{.*}}encoding: [0x20,0x06,0x00,0x4d,0x16,0x60]
; CHECK-NEXT: CEXEC 0, 710401, 3{{.*}}encoding: [0x02,0xd8,0xd7,0x6a]
; CHECK-NEXT: CMOVCG A0, 5967, 3{{.*}}encoding: [0x60,0x06,0x00,0x4f,0x17,0x60]
; CPU: error: instruction requires: TMS34020

;--- raw.s
        CMOVGC A5,0x054d,0
        CMOVGC A0,0x194d,0
        CMOVCG B7,0x164f,0
        CMOVCG SP,0x194f,0
        CMOVCG B0,0x0c4f,0
        CMOVGC A0,0x0d4d,0
        CMOVGC B7,0x094d,3
        CMOVGC B7,0x054d,3
        CMOVGC A0,0x164d,3
        CEXEC 0,0x0ad701,3
        CMOVCG A0,0x174f,3
;--- named.s
        MOVF A5,RA5
        movf a0,rb9
        MOVF RB6,B7
        MOVF RB9,SP
        MOVF STATUS,B0
        MOVF A0,CONFIG
        .coproc 3
        MOVF B7,RA9
        MOVF B7,RA5
        MOVF A0,RB6
        ADDF RA5,RB6,RB7
        MOVF RB7,A0
