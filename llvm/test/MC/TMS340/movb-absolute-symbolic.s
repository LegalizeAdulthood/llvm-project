; RUN: llvm-mc -triple=tms340 -mcpu=tms34010 -mattr=-ti-coff -filetype=obj %s -o %t
; RUN: llvm-readobj --relocations --expand-relocs --hex-dump=.text %t | FileCheck %s
; RUN: llvm-mc -triple=tms340 -mcpu=tms34010 %s | FileCheck %s --check-prefix=ASM
; RUN: llvm-mc -triple=tms340 -mcpu=tms34020 -mattr=-ti-coff -filetype=obj %s -o %t
; RUN: llvm-readobj --relocations --expand-relocs --hex-dump=.text %t | FileCheck %s
; RUN: llvm-mc -triple=tms340 -mcpu=tms34020 %s | FileCheck %s --check-prefix=ASM

        MOVB A1, @ext+3
        MOVB @local_target-5, B12
        MOVB @ext-2147483648, @local_target+2147483647
local_target:
        MOVB @absolute_value, A0
        .set absolute_value, 4294967295

; ASM: MOVB A1, @ext+3
; ASM: MOVB @local_target-5, B12
; ASM: MOVB @ext-2147483648, @local_target+2147483647

; CHECK:      .rel.text {
; CHECK:      Offset: 0x2
; CHECK-NEXT: Type: Unknown (1)
; CHECK-NEXT: Symbol: ext
; CHECK:      Offset: 0x8
; CHECK-NEXT: Type: Unknown (1)
; CHECK-NEXT: Symbol: local_target
; CHECK:      Offset: 0xE
; CHECK-NEXT: Type: Unknown (1)
; CHECK-NEXT: Symbol: ext
; CHECK:      Offset: 0x12
; CHECK-NEXT: Type: Unknown (1)
; CHECK-NEXT: Symbol: local_target
; CHECK-NOT:  Offset:
; CHECK:      Hex dump of section '.text':
; CHECK-NEXT: 0x00000000 e1050300 0000fc07 fbffffff 40030000
; CHECK-NEXT: 0x00000010 0080ffff ff7fe007 ffffffff
