; RUN: llvm-mc -triple=tms340 -mcpu=tms34010 -mattr=-ti-coff -filetype=obj %s -o %t
; RUN: llvm-readobj --relocations --expand-relocs --hex-dump=.text %t | FileCheck %s
; RUN: llvm-mc -triple=tms340 -mcpu=tms34020 -mattr=-ti-coff -filetype=obj %s -o %t
; RUN: llvm-readobj --relocations --expand-relocs --hex-dump=.text %t | FileCheck %s

        MOVE A1, @dst+5
        MOVE @src-7, B12, 1
        MOVE @src+9, @dst-11, 1
        MOVE @src+13, *SP+, 1
        MOVE @3, @dst+15
        MOVE @src-17, @17

; CHECK:      .rel.text {
; CHECK:      Offset: 0x2
; CHECK-NEXT: Type: Unknown (1)
; CHECK-NEXT: Symbol: dst
; CHECK:      Offset: 0x8
; CHECK-NEXT: Type: Unknown (1)
; CHECK-NEXT: Symbol: src
; CHECK:      Offset: 0xE
; CHECK-NEXT: Type: Unknown (1)
; CHECK-NEXT: Symbol: src
; CHECK:      Offset: 0x12
; CHECK-NEXT: Type: Unknown (1)
; CHECK-NEXT: Symbol: dst
; CHECK:      Offset: 0x18
; CHECK-NEXT: Type: Unknown (1)
; CHECK-NEXT: Symbol: src
; CHECK:      Offset: 0x22
; CHECK-NEXT: Type: Unknown (1)
; CHECK-NEXT: Symbol: dst
; CHECK:      Offset: 0x28
; CHECK-NEXT: Type: Unknown (1)
; CHECK-NEXT: Symbol: src
; CHECK-NOT:  Offset:
; CHECK:      Hex dump of section '.text':
; CHECK-NEXT: 0x00000000 81050500 0000bc07 f9ffffff c0070900
; CHECK-NEXT: 0x00000010 0000f5ff ffff0fd6 0d000000 c0050300
; CHECK-NEXT: 0x00000020 00000f00 0000c005 efffffff 11000000
