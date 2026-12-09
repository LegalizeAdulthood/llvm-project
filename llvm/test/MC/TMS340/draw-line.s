; RUN: llvm-mc -triple=tms340 -mcpu=tms34010 -show-encoding %s | FileCheck %s --check-prefix=ENC
; RUN: echo 1a df 9a df 1a df | llvm-mc -triple=tms340 -mcpu=tms34010 -disassemble --hex > %t
; RUN: FileCheck %s --check-prefix=DIS < %t
; RUN: llvm-mc -triple=tms340 -mcpu=tms34010 -show-encoding < %t | FileCheck %s --check-prefix=ENC

; RUN: llvm-mc -triple=tms340 -mcpu=tms34020 -show-encoding %s | FileCheck %s --check-prefix=ENC
; RUN: echo 1a df 9a df 1a df | llvm-mc -triple=tms340 -mcpu=tms34020 -disassemble --hex > %t
; RUN: FileCheck %s --check-prefix=DIS < %t
; RUN: llvm-mc -triple=tms340 -mcpu=tms34020 -show-encoding < %t | FileCheck %s --check-prefix=ENC

; ENC:      LINE 0{{.*}}encoding: [0x1a,0xdf]
; ENC-NEXT: LINE 1{{.*}}encoding: [0x9a,0xdf]
; ENC-NEXT: LINE 0{{.*}}encoding: [0x1a,0xdf]

; DIS:      LINE 0{{$}}
; DIS-NEXT: LINE 1{{$}}
; DIS-NEXT: LINE 0{{$}}

        line
        LINE 1
        LINE 0
