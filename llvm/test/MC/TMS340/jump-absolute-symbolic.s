; RUN: llvm-mc -triple=tms340 -mcpu=tms34010 -mattr=-ti-coff -filetype=obj %s -o %t
; RUN: llvm-readobj --relocations --expand-relocs --hex-dump=.text %t | FileCheck %s
; RUN: llvm-mc -triple=tms340 -mcpu=tms34020 -mattr=-ti-coff -filetype=obj %s -o %t
; RUN: llvm-readobj --relocations --expand-relocs --hex-dump=.text %t | FileCheck %s

        JAUC external+16
        JAEQ target-16
        .section .other,"ax"
target:
        JUMP A0

; CHECK:      .rel.text {
; CHECK:      Offset: 0x2
; CHECK-NEXT: Type: Unknown (1)
; CHECK-NEXT: Symbol: external
; CHECK:      Offset: 0x8
; CHECK-NEXT: Type: Unknown (1)
; CHECK-NEXT: Symbol: target
; CHECK:      Hex dump of section '.text':
; CHECK-NEXT: 0x00000000 80c01000 000080ca f0ffffff
