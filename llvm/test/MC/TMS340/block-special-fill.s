; RUN: llvm-mc -triple=tms340 -mcpu=tms34020 -show-encoding %s | FileCheck %s --check-prefix=ENC
; RUN: echo 37 0a fa 0e fa 0e | llvm-mc -triple=tms340 -mcpu=tms34020 -disassemble --hex > %t
; RUN: FileCheck %s --check-prefix=DIS < %t
; RUN: llvm-mc -triple=tms340 -mcpu=tms34020 -show-encoding < %t | FileCheck %s --check-prefix=ENC
; RUN: echo PFILL XY | not llvm-mc -triple=tms340 -mcpu=tms34010 2>&1 | FileCheck %s --check-prefix=CPU
; RUN: echo TFILL XY | not llvm-mc -triple=tms340 -mcpu=tms34010 2>&1 | FileCheck %s --check-prefix=CPU
; RUN: echo 37 0a | llvm-mc -triple=tms340 -mcpu=tms34010 -disassemble --hex 2>&1 | FileCheck %s --check-prefix=BAD
; RUN: echo fa 0e | llvm-mc -triple=tms340 -mcpu=tms34010 -disassemble --hex 2>&1 | FileCheck %s --check-prefix=BAD

; CPU: error: instruction requires: TMS34020
; BAD-NOT: {{PFILL|TFILL}}
; BAD: warning: invalid instruction encoding
; BAD-NOT: {{PFILL|TFILL}}

; ENC:      PFILL XY{{.*}}encoding: [0x37,0x0a]
; ENC-NEXT: TFILL XY{{.*}}encoding: [0xfa,0x0e]
; ENC-NEXT: TFILL XY{{.*}}encoding: [0xfa,0x0e]

; DIS:      PFILL XY{{$}}
; DIS-NEXT: TFILL XY{{$}}
; DIS-NEXT: TFILL XY{{$}}

        pfill xy
        TFILL XY
        tfill
