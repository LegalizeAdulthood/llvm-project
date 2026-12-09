; RUN: llvm-mc -triple=tms340 -mattr=+ti-coff -filetype=obj %s -o %t.obj
; RUN: %python %S/Inputs/print-ti-coff.py %t.obj | FileCheck %s

; The .bss reservation has a padded size of 32 bits and no file payload.
; CHECK:      magic=0090 sections=4 timestamp=0 symbols=186 count=8 optional=0 flags=0044
; CHECK-NEXT: .text paddr=0 vaddr=0 bits=16 raw=180 reloc=0/0 line=0/0 flags=0020 reserved=0 page=0
; CHECK-NEXT:   data 0003
; CHECK-NEXT: .data paddr=0 vaddr=0 bits=16 raw=182 reloc=0/0 line=0/0 flags=0040 reserved=0 page=0
; CHECK-NEXT:   data 5555
; CHECK-NEXT: .bss paddr=0 vaddr=0 bits=32 raw=0 reloc=0/0 line=0/0 flags=0080 reserved=0 page=0
; CHECK-NEXT: .more paddr=0 vaddr=0 bits=16 raw=184 reloc=0/0 line=0/0 flags=0040 reserved=0 page=0
; CHECK-NEXT:   data 3412
; CHECK:      file size=330

        .section .more,"aw"
        .short 0x1234
        .bss
        .space 3
        .data
        .short 0x5555
        .text
        NOP
