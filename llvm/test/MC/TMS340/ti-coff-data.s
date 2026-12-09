; RUN: llvm-mc -triple=tms340 -mattr=+ti-coff -filetype=obj %s -o %t.obj
; RUN: %python %S/Inputs/print-ti-coff.py %t.obj | FileCheck %s

; Named sections follow the standard sections in source order. The first
; payload starts at 20 + 3 * 40 and the one-byte .data is padded to a word.
; CHECK:      magic=0090 sections=3 timestamp=0 symbols=148 count=6 optional=0 flags=0110
; CHECK-NEXT: .text paddr=0 vaddr=0 bits=16 raw=140 reloc=0/0 line=0/0 flags=0420 reserved=0 page=0
; CHECK-NEXT:   data 0003
; CHECK-NEXT: .data paddr=0 vaddr=0 bits=16 raw=142 reloc=0/0 line=0/0 flags=0040 reserved=0 page=0
; CHECK-NEXT:   data 1200
; CHECK-NEXT: table123 paddr=0 vaddr=0 bits=32 raw=144 reloc=0/0 line=0/0 flags=0040 reserved=0 page=0
; CHECK-NEXT:   data 56343412
; CHECK:      file size=256

        .section table123,"aw"
        .short 0x3456, 0x1234
        .data
        .byte 0x12
        .text
        NOP
