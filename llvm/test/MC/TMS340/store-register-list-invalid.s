; RUN: llvm-mc -triple=tms340 -mcpu=tms34010 -verify < %s
; RUN: llvm-mc -triple=tms340 -mcpu=tms34020 -verify < %s

; expected-error@+1 {{pointer and register list must use the same register file}}
        MMTM A1, B2
; expected-error@+1 {{pointer and register list must use the same register file}}
        MMTM SP, A0, B1
; expected-error@+1 {{pointer and register list must use the same register file}}
        MMTM B15, A2
; expected-error@+1 {{register list cannot include its pointer register}}
        MMTM B1, B1
; expected-error@+1 {{register list cannot include its pointer register}}
        MMTM SP, B15
; expected-error@+1 {{duplicate register in list}}
        MMTM A0, A2, A2
; expected-error@+1 {{register mask must fit in unsigned 16 bits}}
        MMTM A1, 65536
; expected-error@+1 {{expected TMS340 register}}
        MMTM A1,
