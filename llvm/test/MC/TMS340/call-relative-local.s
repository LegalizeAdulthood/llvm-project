; RUN: llvm-mc -triple=tms340 -mcpu=tms34010 -mattr=-ti-coff -filetype=obj %s -o %t
; RUN: llvm-readobj --relocations --hex-dump=.text %t | FileCheck %s
; RUN: llvm-mc -triple=tms340 -mcpu=tms34020 -mattr=-ti-coff -filetype=obj %s -o %t
; RUN: llvm-readobj --relocations --hex-dump=.text %t | FileCheck %s

entry:
        NOP
        CALLR callee
        CALLR entry+16
callee:
        CALLR 0

; CHECK:      Relocations [
; CHECK-NEXT: ]
; CHECK:      Hex dump of section '.text':
; CHECK-NEXT: 0x00000000 00033f0d 02003f0d fcff3f0d f9ff
