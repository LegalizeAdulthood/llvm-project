; RUN: split-file %s %t
; RUN: llvm-mc -triple=tms340 -mcpu=tms34020 -show-encoding %t/named.s | FileCheck %s
; RUN: llvm-mc -triple=tms340 -mcpu=tms34020 -filetype=obj %t/named.s -o %t.named
; RUN: llvm-mc -triple=tms340 -mcpu=tms34020 -filetype=obj %t/raw.s -o %t.raw
; RUN: cmp %t.named %t.raw
; RUN: %python %S/Inputs/print-ti-coff.py --section-hex=.text %t.named | llvm-mc -triple=tms340 -mcpu=tms34020 -disassemble --hex > %t.s
; RUN: llvm-mc -triple=tms340 -mcpu=tms34020 -filetype=obj %t.s -o %t.roundtrip
; RUN: cmp %t.named %t.roundtrip
; RUN: echo SUBD RA5, RB6, RB7 | not llvm-mc -triple=tms340 -mcpu=tms34010 2>&1 | FileCheck %s --check-prefix=CPU

; TI handbook pp. 7-89, 7-139, and 7-171 to 7-172. Check both
; precisions in one object, including the SUBD and MPYD examples.
; CHECK: CEXEC{{.*}}encoding: [0x06,0xd8,0xd7,0x0a]
; CHECK-NEXT: CEXEC{{.*}}encoding: [0x07,0xd8,0xd7,0x0a]
; CHECK-NEXT: CEXEC{{.*}}encoding: [0x0f,0xd8,0xd7,0x0a]
; CHECK-NEXT: CEXEC{{.*}}encoding: [0x0f,0xd8,0x6a,0x0b]
; CHECK-NEXT: CEXEC{{.*}}encoding: [0x22,0xd8,0xd7,0x0a]
; CHECK-NEXT: CEXEC{{.*}}encoding: [0x23,0xd8,0xd7,0x0a]
; CHECK-NEXT: CEXEC{{.*}}encoding: [0x23,0xd8,0xd7,0x0a]
; CHECK-NEXT: CEXEC{{.*}}encoding: [0x26,0xd8,0xcb,0x14]
; CHECK-NEXT: CEXEC{{.*}}encoding: [0x27,0xd8,0xcb,0x14]
; CHECK-NEXT: CEXEC{{.*}}encoding: [0x07,0xd8,0x67,0x6a]
; CHECK-NEXT: CEXEC{{.*}}encoding: [0x23,0xd8,0xc7,0x6a]
; CHECK-NEXT: CEXEC{{.*}}encoding: [0x27,0xd8,0xd7,0x6a]
; CPU: error: instruction requires: TMS34020

;--- raw.s
        CEXEC 0,0xad703,0
        CEXEC 1,0xad703,0
        CEXEC 1,0xad707,0
        CEXEC 1,0xb6a07,0
        CEXEC 0,0xad711,0
        CEXEC 1,0xad711,0
        CEXEC 1,0xad711,0
        CEXEC 0,0x14cb13,0
        CEXEC 1,0x14cb13,0
        CEXEC 1,0xa6703,3
        CEXEC 1,0xac711,3
        CEXEC 1,0xad713,3
;--- named.s
        SUBF RA5,RB6,RB7
        SUBD RA5,RB6,RB7
        subd rb6,ra5,rb7
        SUBD CT,RA5,C
        MPYF RA5,RB6,RB7
        MPYD RA5,RB6,RB7
        MPYD RB6,RA5,RB7
        DIVF C,RB6,CT
        DIVD C,RB6,CT
        .coproc 3
        SUBD RA5,RB3,RA7
        MPYD RA5,RB6,RA7
        DIVD RA5,RB6,RB7
