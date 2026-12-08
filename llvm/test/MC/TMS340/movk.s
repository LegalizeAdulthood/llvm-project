; RUN: llvm-mc -triple=tms340 -show-encoding < %s | FileCheck %s --check-prefix=ENC

; RUN: llvm-mc -triple=tms340 -mcpu=tms34010 -show-encoding < %s | FileCheck %s --check-prefix=ENC
; RUN: echo "0xb3 0x18 0x33 0x18 0x13 0x18" | llvm-mc -triple=tms340 -mcpu=tms34010 -disassemble > %t
; RUN: FileCheck %s --check-prefix=DIS < %t
; RUN: llvm-mc -triple=tms340 -mcpu=tms34010 -show-encoding < %t | FileCheck %s --check-prefix=ENC

; RUN: llvm-mc -triple=tms340 -mcpu=tms34020 -show-encoding < %s | FileCheck %s --check-prefix=ENC
; RUN: echo "0xb3 0x18 0x33 0x18 0x13 0x18" | llvm-mc -triple=tms340 -mcpu=tms34020 -disassemble > %t
; RUN: FileCheck %s --check-prefix=DIS < %t
; RUN: llvm-mc -triple=tms340 -mcpu=tms34020 -show-encoding < %t | FileCheck %s --check-prefix=ENC

; RUN: not llvm-mc -triple=tms340 -mcpu=tms34030 < %s 2>&1 | FileCheck %s --check-prefix=CPU
; RUN: echo 0xb3 0x18 | not llvm-mc -triple=tms340 -mcpu=tms34030 -disassemble 2>&1 | FileCheck %s --check-prefix=CPU

; CPU: unknown TMS340 CPU 'tms34030'

; TI TMS34010 User's Guide (1988), p. 12-161, and TMS34020 User's Guide
; (August 1990), p. 13-169: 0001 10KK KKKR DDDD.
; B3 selects R=1 and D=3 in each case. K=32 is encoded as K=0.
; ENC: MOVK 5, B3{{.*}}encoding: [0xb3,0x18]
; ENC-NEXT: MOVK 1, B3{{.*}}encoding: [0x33,0x18]
; ENC-NEXT: MOVK 32, B3{{.*}}encoding: [0x13,0x18]
; DIS: MOVK 5, B3{{$}}
; DIS-NEXT: MOVK 1, B3{{$}}
; DIS-NEXT: MOVK 32, B3{{$}}
        MOVK 5, B3
        MOVK 1, B3
        MOVK 32, B3
