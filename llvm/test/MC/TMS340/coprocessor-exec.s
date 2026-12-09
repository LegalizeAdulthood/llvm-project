; RUN: llvm-mc -triple=tms340 -mcpu=tms34020 -show-encoding %s | FileCheck %s --check-prefix=ENC
; RUN: echo 00 d8 00 00 7f d8 ff bf 00 06 80 00 00 a0 00 06 00 40 00 40 00 06 80 ff ff ff 00 d8 00 a0 00 03 | llvm-mc -triple=tms340 -mcpu=tms34020 -disassemble --hex > %t
; RUN: FileCheck %s --check-prefix=DIS < %t
; RUN: llvm-mc -triple=tms340 -mcpu=tms34020 -show-encoding < %t | FileCheck %s --check-prefix=ENC
; RUN: echo CEXEC 0, 0 | not llvm-mc -triple=tms340 -mcpu=tms34010 2>&1 | FileCheck %s --check-prefix=CPU
; RUN: echo 00 d8 00 03 | llvm-mc -triple=tms340 -mcpu=tms34010 -disassemble --hex 2>&1 | FileCheck %s --check-prefix=BAD
; RUN: echo 00 06 00 03 | llvm-mc -triple=tms340 -mcpu=tms34010 -disassemble --hex 2>&1 | FileCheck %s --check-prefix=BAD
; RUN: echo .coproc 1 | not llvm-mc -triple=tms340 -mcpu=tms34010 2>&1 | FileCheck %s --check-prefix=DIRECTIVE

; CPU: error: instruction requires: TMS34020
; DIRECTIVE: error: directive requires: TMS34020
; BAD-NOT: CEXEC
; BAD: warning: invalid instruction encoding
; BAD: NOP
; BAD-NOT: CEXEC

; ENC:      CEXEC 0, 0, 0{{.*}}encoding: [0x00,0xd8,0x00,0x00]
; ENC-NEXT: CEXEC 1, 2096959, 5{{.*}}encoding: [0x7f,0xd8,0xff,0xbf]
; ENC-NEXT: CEXEC 1, 0, 5, L{{.*}}encoding: [0x00,0x06,0x80,0x00,0x00,0xa0]
; ENC-NEXT: CEXEC 0, 64, 2, L{{.*}}encoding: [0x00,0x06,0x00,0x40,0x00,0x40]
; ENC-NEXT: CEXEC 1, 2097151, 7, L{{.*}}encoding: [0x00,0x06,0x80,0xff,0xff,0xff]
; ENC-NEXT: CEXEC 0, 0, 5{{.*}}encoding: [0x00,0xd8,0x00,0xa0]
; ENC-NEXT: NOP{{.*}}encoding: [0x00,0x03]

; DIS:      CEXEC 0, 0, 0{{$}}
; DIS-NEXT: CEXEC 1, 2096959, 5{{$}}
; DIS-NEXT: CEXEC 1, 0, 5, L{{$}}
; DIS-NEXT: CEXEC 0, 64, 2, L{{$}}
; DIS-NEXT: CEXEC 1, 2097151, 7, L{{$}}
; DIS-NEXT: CEXEC 0, 0, 5{{$}}
; DIS-NEXT: NOP{{$}}

        cexec 0,0
        .coproc 5
        CEXEC 1,0x1fff3f
        CEXEC 1,0,l
        CEXEC 0,64,2
        CEXEC 1,0x1fffff,7,L
        CEXEC 0,0
        NOP
