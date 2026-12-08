; RUN: llvm-mc -triple=tms340 -show-encoding < %s | FileCheck %s --check-prefix=ENC
; RUN: echo "0xb3 0x18" | llvm-mc -triple=tms340 -disassemble > %t
; RUN: FileCheck %s --check-prefix=DIS < %t
; RUN: llvm-mc -triple=tms340 -show-encoding < %t | FileCheck %s --check-prefix=ENC

; TI TMS34010 data sheet, instruction set table: 0001 10KK KKKR DDDD.
; K=5, R=1 (bank B), D=3 gives word 0x18b3, stored little endian.
; ENC: MOVK 5, B3{{.*}}encoding: [0xb3,0x18]
; DIS: MOVK 5, B3{{$}}
        MOVK 5, B3
