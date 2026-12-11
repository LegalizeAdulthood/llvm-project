; RUN: split-file %s %t
; RUN: llvm-mc -triple=tms340 -mcpu=tms34020 -show-encoding %t/named.s | FileCheck %s
; RUN: llvm-mc -triple=tms340 -mcpu=tms34020 -filetype=obj %t/named.s -o %t.named
; RUN: llvm-mc -triple=tms340 -mcpu=tms34020 -filetype=obj %t/raw.s -o %t.raw
; RUN: cmp %t.named %t.raw
; RUN: %python %S/Inputs/print-ti-coff.py --section-hex=.text %t.named | llvm-mc -triple=tms340 -mcpu=tms34020 -disassemble --hex > %t.s
; RUN: llvm-mc -triple=tms340 -mcpu=tms34020 -filetype=obj %t.s -o %t.roundtrip
; RUN: cmp %t.named %t.roundtrip
; RUN: echo MOVD A5, A6, RA7 | not llvm-mc -triple=tms340 -mcpu=tms34010 2>&1 | FileCheck %s --check-prefix=CPU

; TI handbook pp. 7-119 and 7-121. The ID 3 sequence loads and reads
; back both halves of double-precision values.
; CHECK: CMOVGC{{.*}}encoding: [0x45,0x06,0x86,0x4d,0x07,0x00]
; CHECK-NEXT: CMOVCG{{.*}}encoding: [0x65,0x06,0x86,0x4f,0x07,0x00]
; CHECK-NEXT: CMOVGC{{.*}}encoding: [0x55,0x06,0x86,0x4d,0x17,0x00]
; CHECK-NEXT: CMOVCG{{.*}}encoding: [0x75,0x06,0x86,0x4f,0x17,0x00]
; CHECK-NEXT: CMOVGC{{.*}}encoding: [0x55,0x06,0x96,0x4d,0x05,0x60]
; CHECK-NEXT: CMOVGC{{.*}}encoding: [0x45,0x06,0x86,0x4d,0x16,0x60]
; CHECK-NEXT: CEXEC{{.*}}encoding: [0x03,0xd8,0xd7,0x6a]
; CHECK-NEXT: CMOVCG{{.*}}encoding: [0x75,0x06,0x8f,0x4f,0x17,0x60]
; CPU: error: instruction requires: TMS34020

;--- raw.s
        CMOVGC A5,A6,1,0x074d,0
        CMOVCG A5,A6,1,0x074f,0
        CMOVGC B5,A6,1,0x174d,0
        CMOVCG B5,A6,1,0x174f,0
        CMOVGC B5,B6,1,0x054d,3
        CMOVGC A5,A6,1,0x164d,3
        CEXEC 1,0x0ad701,3
        CMOVCG B5,SP,1,0x174f,3
;--- named.s
        MOVD A5,A6,RA7
        MOVD RA7,A5,A6
        MOVD B5,A6,RB7
        MOVD RB7,B5,A6
        .coproc 3
        movd b5,b6,ra5
        MOVD A5,A6,RB6
        ADDD RA5,RB6,RB7
        MOVD RB7,B5,SP
