; RUN: split-file %s %t
; RUN: llvm-mc -triple=tms340 -mcpu=tms34020 -show-encoding %t/named.s | FileCheck %s
; RUN: llvm-mc -triple=tms340 -mcpu=tms34020 -filetype=obj %t/named.s -o %t.named
; RUN: llvm-mc -triple=tms340 -mcpu=tms34020 -filetype=obj %t/raw.s -o %t.raw
; RUN: cmp %t.named %t.raw
; RUN: %python %S/Inputs/print-ti-coff.py --section-hex=.text %t.named | llvm-mc -triple=tms340 -mcpu=tms34020 -disassemble --hex > %t.s
; RUN: llvm-mc -triple=tms340 -mcpu=tms34020 -filetype=obj %t.s -o %t.roundtrip
; RUN: cmp %t.named %t.roundtrip
; RUN: echo SUBF RA5, RB6, RB7 | not llvm-mc -triple=tms340 -mcpu=tms34010 2>&1 | FileCheck %s --check-prefix=CPU

; TI handbook pp. 7-89, 7-139, and 7-171 to 7-172. The second SUBF
; reverses the arithmetic while retaining the same RA and RB fields.
; CHECK: CEXEC{{.*}}encoding: [0x06,0xd8,0xd7,0x0a]
; CHECK-NEXT: CEXEC{{.*}}encoding: [0x0e,0xd8,0xd7,0x0a]
; CHECK-NEXT: CEXEC{{.*}}encoding: [0x0e,0xd8,0x6a,0x0b]
; CHECK-NEXT: CEXEC{{.*}}encoding: [0x06,0xd8,0xcb,0x14]
; CHECK-NEXT: CEXEC{{.*}}encoding: [0x22,0xd8,0xd7,0x0a]
; CHECK-NEXT: CEXEC{{.*}}encoding: [0x22,0xd8,0xd7,0x0a]
; CHECK-NEXT: CEXEC{{.*}}encoding: [0x22,0xd8,0xcb,0x14]
; CHECK-NEXT: CEXEC{{.*}}encoding: [0x26,0xd8,0xd7,0x0a]
; CHECK-NEXT: CEXEC{{.*}}encoding: [0x26,0xd8,0x6a,0x0b]
; CHECK-NEXT: CEXEC{{.*}}encoding: [0x26,0xd8,0xcb,0x14]
; CHECK-NEXT: CEXEC{{.*}}encoding: [0x26,0xd8,0xd7,0x6a]
; CPU: error: instruction requires: TMS34020

;--- raw.s
        CEXEC 0,0xad703,0
        CEXEC 0,0xad707,0
        CEXEC 0,0xb6a07,0
        CEXEC 0,0x14cb03,0
        CEXEC 0,0xad711,0
        CEXEC 0,0xad711,0
        CEXEC 0,0x14cb11,0
        CEXEC 0,0xad713,0
        CEXEC 0,0xb6a13,0
        CEXEC 0,0x14cb13,0
        CEXEC 0,0xad713,3
;--- named.s
        SUBF RA5,RB6,RB7
        subf rb6,ra5,rb7
        SUBF CT,RA5,C
        SUBF C,RB6,CT
        MPYF RA5,RB6,RB7
        MPYF RB6,RA5,RB7
        MPYF RB6,C,CT
        DIVF RA5,RB6,RB7
        DIVF RA5,CT,C
        DIVF C,RB6,CT
        .coproc 3
        DIVF RA5,RB6,RB7
