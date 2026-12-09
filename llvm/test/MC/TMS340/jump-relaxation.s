; RUN: llvm-mc -triple=tms340 -mcpu=tms34010 -mattr=-ti-coff -filetype=obj %s -o %t
; RUN: llvm-readobj --relocations --expand-relocs --hex-dump=.text --hex-dump=.fwd127 --hex-dump=.cascade --hex-dump=.back127 --hex-dump=.back128 --hex-dump=.fallback --hex-dump=.numeric --hex-dump=.delta %t | FileCheck %s
; RUN: llvm-mc -triple=tms340 -mcpu=tms34020 -mattr=-ti-coff -filetype=obj %s -o %t
; RUN: llvm-readobj --relocations --expand-relocs --hex-dump=.text --hex-dump=.fwd127 --hex-dump=.cascade --hex-dump=.back127 --hex-dump=.back128 --hex-dump=.fallback --hex-dump=.numeric --hex-dump=.delta %t | FileCheck %s

; RUN: llvm-mc -triple=tms340 -mcpu=tms34010 -mc-relax-all -mattr=-ti-coff -filetype=obj %s -o %t
; RUN: llvm-readobj --hex-dump=.fallback --hex-dump=.numeric --hex-dump=.forced %t | FileCheck %s --check-prefix=ALL
; RUN: llvm-mc -triple=tms340 -mcpu=tms34020 -mc-relax-all -mattr=-ti-coff -filetype=obj %s -o %t
; RUN: llvm-readobj --hex-dump=.fallback --hex-dump=.numeric --hex-dump=.forced %t | FileCheck %s --check-prefix=ALL

.text
back:
        JRUC near
        NOP
near:
        JREQ back
        JRNE next
next:
        NOP

        .section .fwd127,"ax"
        JRNV fwd127
        .space 254
fwd127:
        NOP

        .section .cascade,"ax"
        JRUC end
        JREQ farther
        .space 252
end:
        NOP
        .space 4
farther:
        NOP

        .section .back127,"ax"
back127:
        .space 252
        JRN back127

        .section .back128,"ax"
back128:
        .space 254
        JRN back128

        .section .fallback,"ax"
        JRUC far_target
        .space 65536
far_target:
        NOP

        .section .numeric,"ax"
        JRGT 1048576

        .section .delta,"ax"
        JRLT $+524320

        .section .forced,"ax"
        JRUC forced_next, L
forced_next:
        NOP

; CHECK:      .rel.fallback {
; CHECK:      Offset: 0x2
; CHECK-NEXT: Type: Unknown (1)
; CHECK-NEXT: Symbol: far_target
; CHECK:      .rel.delta {
; CHECK:      Offset: 0x2
; CHECK-NEXT: Type: Unknown (1)
; CHECK-NEXT: Symbol: .L{{[0-9]+}}
; CHECK:      Hex dump of section '.text':
; CHECK-NEXT: 0x00000000 01c00003 fdca0003 0003
; CHECK:      Hex dump of section '.fwd127':
; CHECK-NEXT: 0x00000000 7fcd0000
; CHECK:      Hex dump of section '.cascade':
; CHECK-NEXT: 0x00000000 00c08000 00ca8100
; CHECK:      Hex dump of section '.back127':
; CHECK:      0x000000f0 00000000 00000000 00000000 81ce
; CHECK:      Hex dump of section '.back128':
; CHECK:      0x000000f0 00000000 00000000 00000000 000000ce
; CHECK-NEXT: 0x00000100 7fff
; CHECK:      Hex dump of section '.fallback':
; CHECK-NEXT: 0x00000000 80c00000 00000000
; CHECK:      Hex dump of section '.numeric':
; CHECK-NEXT: 0x00000000 80c70000 1000
; CHECK:      Hex dump of section '.delta':
; CHECK-NEXT: 0x00000000 80c42000 0800

; ALL:      Hex dump of section '.fallback':
; ALL-NEXT: 0x00000000 80c00000 00000000
; ALL:      Hex dump of section '.numeric':
; ALL-NEXT: 0x00000000 80c70000 1000
; ALL:      Hex dump of section '.forced':
; ALL-NEXT: 0x00000000 00c00000 0003
