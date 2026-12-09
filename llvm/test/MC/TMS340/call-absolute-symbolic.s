; RUN: llvm-mc -triple=tms340 -mcpu=tms34010 -mattr=-ti-coff -filetype=obj %s -o %t
; RUN: llvm-readobj --relocations --expand-relocs --hex-dump=.text %t | FileCheck %s
; RUN: llvm-mc -triple=tms340 -mcpu=tms34020 -mattr=-ti-coff -filetype=obj %s -o %t
; RUN: llvm-readobj --relocations --expand-relocs --hex-dump=.text %t | FileCheck %s

        CALLA callee+32
        CALLA local_callee-16
        .section .other,"ax"
local_callee:
        JUMP A1

; CHECK:      .rel.text {
; CHECK:      Offset: 0x2
; CHECK-NEXT: Type: Unknown (1)
; CHECK-NEXT: Symbol: callee
; CHECK:      Offset: 0x8
; CHECK-NEXT: Type: Unknown (1)
; CHECK-NEXT: Symbol: local_callee
; CHECK:      Hex dump of section '.text':
; CHECK-NEXT: 0x00000000 5f0d2000 00005f0d f0ffffff
