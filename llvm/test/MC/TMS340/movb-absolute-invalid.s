; RUN: llvm-mc -triple=tms340 -mcpu=tms34010 -verify %s
; RUN: llvm-mc -triple=tms340 -mcpu=tms34020 -verify %s

; expected-error@+1 {{bit address does not fit in unsigned 32 bits}}
        MOVB A0, @4294967296
; expected-error@+1 {{bit address does not fit in unsigned 32 bits}}
        MOVB @-1, B1
; expected-error@+1 {{expected absolute expression}}
        MOVB A0, @unresolved
; expected-error@+1 {{expected absolute expression}}
        MOVB @unresolved, A1
; expected-error@+1 {{MOVB with an absolute address requires a direct register operand}}
        MOVB @8, *A2
; expected-error@+1 {{MOVB with an absolute address requires a direct register operand}}
        MOVB *B1, @8
; expected-error@+1 {{expected TMS340 register}}
        MOVB @4, A16
; expected-error@+1 {{expected newline}}
        MOVB A0, @32, 1
