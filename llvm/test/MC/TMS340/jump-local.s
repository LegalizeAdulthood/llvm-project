; RUN: llvm-mc -triple=tms340 -mcpu=tms34010 -mattr=-ti-coff -filetype=obj %s -o %t
; RUN: llvm-readobj --relocations --hex-dump=.text %t | FileCheck %s
; RUN: llvm-mc -triple=tms340 -mcpu=tms34020 -mattr=-ti-coff -filetype=obj %s -o %t
; RUN: llvm-readobj --relocations --hex-dump=.text %t | FileCheck %s

        JRUC target, L
head:
        DSJS A1, head
        DSJEQ B2, target+16
        NOP
target:
        JRNE head+16, L
        DSJ A3, 0
        DSJNE A4, 224

; CHECK:      Relocations [
; CHECK-NEXT: ]
; CHECK:      Hex dump of section '.text':
; CHECK-NEXT: 0x00000000 00c00400 213cb20d 02000003 00cbfbff
; CHECK-NEXT: 0x00000010 830df6ff c40d0200
