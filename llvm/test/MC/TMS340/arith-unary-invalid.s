; RUN: llvm-mc -triple=tms340 -mcpu=tms34010 -verify %s
; RUN: llvm-mc -triple=tms340 -mcpu=tms34020 -verify %s

; expected-error@+1 {{expected TMS340 register}}
        ABS
; expected-error@+1 {{expected newline}}
        ABS A0, A1
; expected-error@+1 {{expected TMS340 register}}
        ABS *A0
; expected-error@+1 {{expected TMS340 register}}
        NEG 0
; expected-error@+1 {{expected TMS340 register}}
        NEG A16
; expected-error@+1 {{expected TMS340 register}}
        NEGB B16
; expected-error@+1 {{expected newline}}
        NEGB A0, W
