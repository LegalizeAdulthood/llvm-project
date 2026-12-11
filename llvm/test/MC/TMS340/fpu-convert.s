; RUN: split-file %s %t
; RUN: llvm-mc -triple=tms340 -mcpu=tms34020 -show-encoding %t/named.s | FileCheck %s
; RUN: llvm-mc -triple=tms340 -mcpu=tms34020 -filetype=obj %t/named.s -o %t.named
; RUN: llvm-mc -triple=tms340 -mcpu=tms34020 -filetype=obj %t/raw.s -o %t.raw
; RUN: cmp %t.named %t.raw
; RUN: %python %S/Inputs/print-ti-coff.py --section-hex=.text %t.named | llvm-mc -triple=tms340 -mcpu=tms34020 -disassemble --hex > %t.s
; RUN: llvm-mc -triple=tms340 -mcpu=tms34020 -filetype=obj %t.s -o %t.roundtrip
; RUN: cmp %t.named %t.roundtrip
; RUN: echo CVFD RA5, RB7 | not llvm-mc -triple=tms340 -mcpu=tms34010 2>&1 | FileCheck %s --check-prefix=CPU

; TI handbook pp. 7-65 to 7-83. Read each result in its destination width.
; CHECK: CEXEC{{.*}}encoding: [0x3f,0xd8,0x97,0x0a]
; CHECK-NEXT: CMOVCG{{.*}}encoding: [0x60,0x06,0x00,0x4f,0x17,0x00]
; CHECK-NEXT: CEXEC{{.*}}encoding: [0x3f,0xd8,0xb7,0x0a]
; CHECK-NEXT: CMOVCG{{.*}}encoding: [0x60,0x06,0x00,0x4f,0x17,0x00]
; CHECK-NEXT: CEXEC{{.*}}encoding: [0x3e,0xd8,0x97,0x0a]
; CHECK-NEXT: CMOVCG{{.*}}encoding: [0x60,0x06,0x81,0x4f,0x17,0x00]
; CHECK-NEXT: CEXEC{{.*}}encoding: [0x3e,0xd8,0xb7,0x0a]
; CHECK-NEXT: CMOVCG{{.*}}encoding: [0x60,0x06,0x00,0x4f,0x17,0x00]
; CHECK-NEXT: CEXEC{{.*}}encoding: [0x3f,0xd8,0xd7,0x0a]
; CHECK-NEXT: CMOVCG{{.*}}encoding: [0x60,0x06,0x81,0x4f,0x17,0x00]
; CHECK-NEXT: CEXEC{{.*}}encoding: [0x3e,0xd8,0xd7,0x0a]
; CHECK-NEXT: CMOVCG{{.*}}encoding: [0x60,0x06,0x00,0x4f,0x17,0x00]
; CHECK-NEXT: CEXEC{{.*}}encoding: [0x3f,0xd8,0x97,0x14]
; CHECK-NEXT: CEXEC{{.*}}encoding: [0x3e,0xd8,0xab,0x0a]
; CHECK-NEXT: CEXEC{{.*}}encoding: [0x3e,0xd8,0x97,0x6a]
; CHECK-NEXT: CMOVCG{{.*}}encoding: [0x60,0x06,0x81,0x4f,0x17,0x60]
; CPU: error: instruction requires: TMS34020

;--- raw.s
        CEXEC 1,0xa971f,0
        CMOVCG A0,0x174f,0
        CEXEC 1,0xab71f,0
        CMOVCG A0,0x174f,0
        CEXEC 0,0xa971f,0
        CMOVCG A0,A1,1,0x174f,0
        CEXEC 0,0xab71f,0
        CMOVCG A0,0x174f,0
        CEXEC 1,0xad71f,0
        CMOVCG A0,A1,1,0x174f,0
        CEXEC 0,0xad71f,0
        CMOVCG A0,0x174f,0
        CEXEC 1,0x14971f,0
        CEXEC 0,0xaab1f,0
        CEXEC 0,0xa971f,3
        CMOVCG A0,A1,1,0x174f,3
;--- named.s
        CVDF RA5,RB7
        MOVF RB7,A0
        CVDI RA5,RB7
        MOVF RB7,A0
        CVFD RA5,RB7
        MOVD RB7,A0,A1
        CVFI RA5,RB7
        MOVF RB7,A0
        CVID RA5,RB7
        MOVD RB7,A0,A1
        CVIF RA5,RB7
        MOVF RB7,A0
        CVDF C,RB7
        CVFI RA5,CT
        .coproc 3
        cvfd ra5,rb7
        MOVD RB7,A0,A1
