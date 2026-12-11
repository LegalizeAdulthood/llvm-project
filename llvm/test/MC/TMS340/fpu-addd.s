; RUN: split-file %s %t
; RUN: llvm-mc -triple=tms340 -mcpu=tms34020 -show-encoding %t/named.s | FileCheck %s
; RUN: llvm-mc -triple=tms340 -mcpu=tms34020 -filetype=obj %t/named.s -o %t.named
; RUN: llvm-mc -triple=tms340 -mcpu=tms34020 -filetype=obj %t/raw.s -o %t.raw
; RUN: cmp %t.named %t.raw
; RUN: %python %S/Inputs/print-ti-coff.py --section-hex=.text %t.named | llvm-mc -triple=tms340 -mcpu=tms34020 -disassemble --hex > %t.s
; RUN: llvm-mc -triple=tms340 -mcpu=tms34020 -filetype=obj %t.s -o %t.roundtrip
; RUN: cmp %t.named %t.roundtrip
; RUN: echo ADDD RA5, RB6, RB7 | not llvm-mc -triple=tms340 -mcpu=tms34010 2>&1 | FileCheck %s --check-prefix=CPU

; ADDD RA5,RB6,RB7 is the TI handbook example on p. 7-24.
; CHECK:      CEXEC 1, 710401, 0{{.*}}encoding: [0x03,0xd8,0xd7,0x0a]
; CHECK-NEXT: CEXEC 0, 710401, 0{{.*}}encoding: [0x02,0xd8,0xd7,0x0a]
; CHECK-NEXT: CEXEC 1, 710401, 0{{.*}}encoding: [0x03,0xd8,0xd7,0x0a]
; CHECK-NEXT: CEXEC 1, 748033, 3{{.*}}encoding: [0x03,0xd8,0x6a,0x6b]
; CPU: error: instruction requires: TMS34020

;--- raw.s
        CEXEC 1,0x0ad701,0
        CEXEC 0,0x0ad701,0
        CEXEC 1,0x0ad701,0
        CEXEC 1,0x0b6a01,3
;--- named.s
        ADDD RA5,RB6,RB7
        ADDF RA5,RB6,RB7
        addd rb6,ra5,rb7
        .coproc 3
        ADDD RA5,CT,C
