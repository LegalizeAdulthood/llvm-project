; RUN: split-file %s %t
; RUN: llvm-mc -triple=tms340 -mcpu=tms34020 -show-encoding %t/named.s | FileCheck %s
; RUN: llvm-mc -triple=tms340 -mcpu=tms34020 -filetype=obj %t/named.s -o %t.named
; RUN: llvm-mc -triple=tms340 -mcpu=tms34020 -filetype=obj %t/raw.s -o %t.raw
; RUN: cmp %t.named %t.raw
; RUN: %python %S/Inputs/print-ti-coff.py --section-hex=.text %t.named | llvm-mc -triple=tms340 -mcpu=tms34020 -disassemble --hex > %t.s
; RUN: llvm-mc -triple=tms340 -mcpu=tms34020 -filetype=obj %t.s -o %t.roundtrip
; RUN: cmp %t.named %t.roundtrip
; RUN: echo ADDF A5, A6, RA5, RB6, RB7 | not llvm-mc -triple=tms340 -mcpu=tms34010 2>&1 | FileCheck %s --check-prefix=CPU

; TI handbook p. 7-25. Swapping FPU source banks swaps their host
; inputs in the encoding to preserve the indicated register pairing.
; CHECK: CMOVGC{{.*}}encoding: [0x45,0x06,0x06,0x41,0xd7,0x0a]
; CHECK-NEXT: CMOVGC{{.*}}encoding: [0x46,0x06,0x05,0x41,0xd7,0x0a]
; CHECK-NEXT: CMOVGC{{.*}}encoding: [0x55,0x06,0x06,0x41,0xd7,0x0a]
; CHECK-NEXT: CMOVGC{{.*}}encoding: [0x45,0x06,0x16,0x41,0xca,0x0a]
; CHECK-NEXT: CEXEC{{.*}}encoding: [0x02,0xd8,0xd7,0x0a]
; CHECK-NEXT: CMOVGC{{.*}}encoding: [0x55,0x06,0x16,0x41,0xd7,0x6a]
; CPU: error: instruction requires: TMS34020

;--- raw.s
        CMOVGC A5,A6,0,0x0ad741,0
        CMOVGC A6,A5,0,0x0ad741,0
        CMOVGC B5,A6,0,0x0ad741,0
        CMOVGC A5,B6,0,0x0aca41,0
        CEXEC 0,0xad701,0
        CMOVGC B5,B6,0,0x0ad741,3
;--- named.s
        ADDF A5,A6,RA5,RB6,RB7
        ADDF A5,A6,RB6,RA5,RB7
        ADDF B5,A6,RA5,RB6,RB7
        ADDF A5,B6,RA5,RB6,C
        ADDF RA5,RB6,RB7
        .coproc 3
        addf b5,b6,ra5,rb6,rb7
