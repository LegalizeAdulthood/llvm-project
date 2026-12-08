; RUN: llvm-mc -triple=tms340 -mcpu=tms34010 -verify %s
; RUN: llvm-mc -triple=tms340 -mcpu=tms34020 -verify %s

; expected-error@+1 {{bit address does not fit in unsigned 32 bits}}
        MOVB @-1, @0
; expected-error@+1 {{bit address does not fit in unsigned 32 bits}}
        MOVB @4294967296, @0
; expected-error@+1 {{bit address does not fit in unsigned 32 bits}}
        MOVB @0, @-1
; expected-error@+1 {{bit address does not fit in unsigned 32 bits}}
        MOVB @0, @4294967296
; expected-error@+1 {{expected absolute expression}}
        MOVB @unresolved, @0
; expected-error@+1 {{expected absolute expression}}
        MOVB @0, @unresolved
; expected-error@+1 {{expected TMS340 register}}
        MOVB @0, 1
; expected-error@+1 {{expected newline}}
        MOVB @0, @1, 2
