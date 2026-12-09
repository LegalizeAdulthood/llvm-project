; RUN: split-file %s %t
; RUN: llvm-mc -triple=tms340 -mcpu=tms34010 -filetype=obj %t/types.s -o %t/types10.obj
; RUN: llvm-mc -triple=tms340 -mcpu=tms34020 -filetype=obj %t/types.s -o %t/types20.obj
; RUN: %python %S/Inputs/print-ti-coff.py %t/types10.obj | FileCheck %s --check-prefix=DBG
; RUN: %python %S/Inputs/print-ti-coff.py %t/types20.obj | FileCheck %s --check-prefix=DBG
; RUN: llvm-mc -triple=tms340 -filetype=obj -verify %t/bad.s -o %t/bad.obj
; RUN: llvm-mc -triple=tms340 -filetype=obj %t/nested.s -o %t/nested.obj
; RUN: %python %S/Inputs/print-ti-coff.py %t/nested.obj | FileCheck %s --check-prefix=NESTED

; The debug records follow the layout emitted by GSPA 5.01.
; DBG:      .text paddr=0 vaddr=0 bits=48 {{.*}} line={{[1-9][0-9]*}}/5
; DBG-NEXT:   data 000360090003
; DBG-NEXT:   line function=26
; DBG-NEXT:   line 2 address=0
; DBG-NEXT:   line 3 address=16
; DBG-NEXT:   line 4 address=0
; DBG-NEXT:   line function=50
; DBG:      symbol 0 .file value=0 section=-2 type=0 storage=103 aux=1
; DBG-NEXT:   aux 74797065732e730000000000000000000000
; DBG:      symbol 2 pixelpair value=0 section=-2 type=8 storage=10 aux=1
; DBG-NEXT:   aux 0000000018000000000000000a0000000000
; DBG-NEXT: symbol 4 x value=0 section=-1 type=4 storage=8 aux=1
; DBG-NEXT:   aux 000000001000000000000000000000000000
; DBG-NEXT: symbol 6 mode value=16 section=-1 type=14 storage=18 aux=1
; DBG-NEXT:   aux 000000000300000000000000000000000000
; DBG-NEXT: symbol 8 .eos value=0 section=-2 type=8 storage=102 aux=1
; DBG-NEXT:   aux 020000001800000000000000000000000000
; DBG-NEXT: symbol 10 overlay value=0 section=-2 type=9 storage=12 aux=1
; DBG:      symbol 12 full value=0 section=-1 type=5 storage=11 aux=1
; DBG:      symbol 14 low value=0 section=-1 type=14 storage=11 aux=1
; DBG:      symbol 16 .eos value=0 section=-2 type=9 storage=102 aux=1
; DBG-NEXT:   aux 0a0000002000000000000000000000000000
; DBG-NEXT: symbol 18 colors value=0 section=-2 type=10 storage=15 aux=1
; DBG:      symbol 20 red value=1 section=-1 type=11 storage=16 aux=1
; DBG:      symbol 22 blue value=4294967295 section=-1 type=11 storage=16 aux=1
; DBG:      symbol 24 .eos value=0 section=-2 type=10 storage=102 aux=1
; DBG-NEXT:   aux 120000001000000000000000000000000000
; DBG-NEXT: symbol 26 entry value=0 section=1 type=36 storage=2 aux=1
; DBG-NEXT:   aux 0000000020000000{{([0-9a-f]{8})}}320000000000
; DBG-NEXT: symbol 28 .bf value=0 section=1 type=0 storage=101 aux=1
; DBG-NEXT:   aux 000000000100030000000000320000000000
; DBG-NEXT: symbol 30 reg value=0 section=-1 type=4 storage=4 aux=1
; DBG:      symbol 32 slot value=4294967280 section=-1 type=4 storage=1 aux=1
; DBG:      symbol 34 p value=0 section=2 type=8 storage=3 aux=1
; DBG-NEXT:   aux 020000001800000000000000000000000000
; DBG-NEXT: symbol 36 o value=32 section=2 type=9 storage=3 aux=1
; DBG-NEXT:   aux 0a0000002000000000000000000000000000
; DBG-NEXT: symbol 38 color value=64 section=2 type=10 storage=3 aux=1
; DBG-NEXT:   aux 120000001000000000000000000000000000
; DBG-NEXT: symbol 40 value value=0 section=-1 type=4 storage=4 aux=1
; DBG:      symbol 42 .bb value=0 section=1 type=0 storage=100 aux=1
; DBG-NEXT:   aux 000000000200000000000000300000000000
; DBG-NEXT: symbol 44 value value=4294967280 section=-1 type=4 storage=1 aux=1
; DBG:      symbol 46 .eb value=16 section=1 type=0 storage=100 aux=1
; DBG:      symbol 48 .ef value=32 section=1 type=0 storage=101 aux=1
; DBG:      symbol 50 second value=32 section=1 type=36 storage=2 aux=1
; DBG-NEXT:   aux 0000000010000000{{([0-9a-f]{8})}}380000000000
; DBG:      symbol 54 .ef value=48 section=1 type=0 storage=101 aux=1

; NESTED:      symbol 6 .bb value=0 section=1 type=0 storage=100 aux=1
; NESTED-NEXT:   aux 000000000200000000000000120000000000
; NESTED-NEXT: symbol 8 shadow value=0 section=-1 type=4 storage=4 aux=1
; NESTED:      symbol 10 .bb value=16 section=1 type=0 storage=100 aux=1
; NESTED-NEXT:   aux 000000000300000000000000100000000000
; NESTED-NEXT: symbol 12 shadow value=4294967280 section=-1 type=4 storage=1 aux=1
; NESTED:      symbol 14 .eb value=32 section=1 type=0 storage=100 aux=1
; NESTED:      symbol 16 .eb value=48 section=1 type=0 storage=100 aux=1
; NESTED:      symbol 18 .ef value=64 section=1 type=0 storage=101 aux=1

;--- types.s
        .file "types.s"
        .stag pixelpair,24
        .member x,0,4,8,16
        .member mode,16,14,18,3
        .eos
        .utag overlay,32
        .member full,0,5,11,32
        .member low,0,14,11,16
        .eos
        .etag colors,16
        .member red,1,11,16,16
        .member blue,-1,11,16,16
        .eos
        .text
        .sym entry,entry,36,2
entry:
        .func 1
        .sym reg,0,4,4
        .sym slot,-16,4,1
        .sym p,p,8,3,24,pixelpair
        .sym o,o,9,3,32,overlay
        .sym color,color,10,3,16,colors
        .sym value,0,4,4
        .block 2
        .sym value,-16,4,1
        .line 2
        NOP
        .endblock 3
        .line 3
        .line 4,entry
        RETS
        .endfunc 4
        .sym second,second,36,2
        .func 6
second:
        NOP
        .endfunc 7
        .data
p:      .space 24
o:      .long 1234
color:  .word 1
        .end

;--- bad.s
        .endfunc ; expected-error {{.endfunc without .func}}
        .line 1 ; expected-error {{.line outside a TI debug function}}
        .endblock ; expected-error {{.endblock without .block}}
        .block ; expected-error {{.block outside a TI debug function}}
        .member x,0 ; expected-error {{.member outside a TI debug tag}}
        .eos ; expected-error {{.eos without a TI debug tag}}
        .func ; expected-error {{.func requires a preceding function .sym}}

;--- nested.s
        .file "nested.s"
        .text
        .sym work,work,36,2
work:
        .func 1
        .block 2
        .sym shadow,0,4,4
        NOP
        .block 3
        .sym shadow,-16,4,1
        NOP
        .endblock 4
        NOP
        .endblock 5
        RETS
        .endfunc 6

;--- layout.cmd
MEMORY
{
  ROM : origin = 01000h, length = 0400h
  RAM : origin = 02000h, length = 0400h
}
SECTIONS
{
  .text : {} > ROM
  .data : {} > RAM
  .bss : {} > RAM
}
