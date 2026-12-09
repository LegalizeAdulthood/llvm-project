; RUN: llvm-mc -triple=tms340 -mcpu=tms34020 -show-encoding %s | FileCheck %s --check-prefix=ENC
; RUN: echo 1a de 9a de 9a df | llvm-mc -triple=tms340 -mcpu=tms34020 -disassemble --hex > %t
; RUN: FileCheck %s --check-prefix=DIS < %t
; RUN: llvm-mc -triple=tms340 -mcpu=tms34020 -show-encoding < %t | FileCheck %s --check-prefix=ENC
; RUN: echo FLINE 0 | not llvm-mc -triple=tms340 -mcpu=tms34010 2>&1 | FileCheck %s --check-prefix=CPU
; RUN: echo 1a de | llvm-mc -triple=tms340 -mcpu=tms34010 -disassemble --hex 2>&1 | FileCheck %s --check-prefix=BAD
; RUN: echo 9a de | llvm-mc -triple=tms340 -mcpu=tms34010 -disassemble --hex 2>&1 | FileCheck %s --check-prefix=BAD

; CPU: error: instruction requires: TMS34020
; BAD-NOT: FLINE
; BAD: warning: invalid instruction encoding
; BAD-NOT: FLINE

; ENC:      FLINE 0{{.*}}encoding: [0x1a,0xde]
; ENC-NEXT: FLINE 1{{.*}}encoding: [0x9a,0xde]
; ENC-NEXT: LINE 1{{.*}}encoding: [0x9a,0xdf]

; DIS:      FLINE 0{{$}}
; DIS-NEXT: FLINE 1{{$}}
; DIS-NEXT: LINE 1{{$}}

        fline 0
        FLINE 1
        LINE 1
