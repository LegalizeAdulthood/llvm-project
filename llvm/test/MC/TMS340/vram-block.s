; RUN: llvm-mc -triple=tms340 -mcpu=tms34020 -show-encoding %s | FileCheck %s --check-prefix=ENC
; RUN: echo 00 0a 57 0a 57 08 c0 0f | llvm-mc -triple=tms340 -mcpu=tms34020 -disassemble --hex > %t
; RUN: FileCheck %s --check-prefix=DIS < %t
; RUN: llvm-mc -triple=tms340 -mcpu=tms34020 -show-encoding < %t | FileCheck %s --check-prefix=ENC
; RUN: echo VLCOL | not llvm-mc -triple=tms340 -mcpu=tms34010 2>&1 | FileCheck %s --check-prefix=CPU
; RUN: echo VFILL L | not llvm-mc -triple=tms340 -mcpu=tms34010 2>&1 | FileCheck %s --check-prefix=CPU
; RUN: echo VBLT B, L | not llvm-mc -triple=tms340 -mcpu=tms34010 2>&1 | FileCheck %s --check-prefix=CPU
; RUN: echo 00 0a | llvm-mc -triple=tms340 -mcpu=tms34010 -disassemble --hex 2>&1 | FileCheck %s --check-prefix=BAD
; RUN: echo 57 0a | llvm-mc -triple=tms340 -mcpu=tms34010 -disassemble --hex 2>&1 | FileCheck %s --check-prefix=BAD
; RUN: echo 57 08 | llvm-mc -triple=tms340 -mcpu=tms34010 -disassemble --hex 2>&1 | FileCheck %s --check-prefix=BAD

; CPU: error: instruction requires: TMS34020
; BAD-NOT: {{VLCOL|VFILL|VBLT}}
; BAD: warning: invalid instruction encoding
; BAD-NOT: {{VLCOL|VFILL|VBLT}}

; ENC:      VLCOL{{.*}}encoding: [0x00,0x0a]
; ENC-NEXT: VFILL L{{.*}}encoding: [0x57,0x0a]
; ENC-NEXT: VBLT B, L{{.*}}encoding: [0x57,0x08]
; ENC-NEXT: FILL L{{.*}}encoding: [0xc0,0x0f]

; DIS:      VLCOL{{$}}
; DIS-NEXT: VFILL L{{$}}
; DIS-NEXT: VBLT B, L{{$}}
; DIS-NEXT: FILL L{{$}}

        vlcol
        vfill l
        vblt b,l
        FILL L
