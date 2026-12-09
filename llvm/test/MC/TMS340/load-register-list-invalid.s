; RUN: llvm-mc -triple=tms340 -mcpu=tms34010 -verify < %s
; RUN: llvm-mc -triple=tms340 -mcpu=tms34020 -verify < %s

; expected-error@+1 {{pointer and register list must use the same register file}}
        MMFM A1, B2
; expected-error@+1 {{pointer and register list must use the same register file}}
        MMFM SP, B0, A1
; expected-error@+1 {{pointer and register list must use the same register file}}
        MMFM A15, B0
; expected-error@+1 {{register list cannot include its pointer register}}
        MMFM B4, B4
; expected-error@+1 {{duplicate register in list}}
        MMFM B1, SP, B15
; expected-error@+1 {{register mask must fit in unsigned 16 bits}}
        MMFM A1, -1
