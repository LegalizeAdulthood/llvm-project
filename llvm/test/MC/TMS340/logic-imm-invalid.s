; RUN: llvm-mc -triple=tms340 -mcpu=tms34010 -verify %s
; RUN: llvm-mc -triple=tms340 -mcpu=tms34020 -verify %s

; expected-error@+1 {{ANDI immediate does not fit in 32 bits}}
        ANDI 4294967296, A0
; expected-error@+1 {{ANDNI immediate does not fit in 32 bits}}
        ANDNI -2147483649, B0
; expected-error@+1 {{ORI immediate does not fit in 32 bits}}
        ori -2147483649, B1
; expected-error@+1 {{XORI immediate does not fit in 32 bits}}
        XORI 4294967296, A1
; expected-error@+1 {{expected newline}}
        ANDI 1, A0, W
; expected-error@+1 {{expected newline}}
        XORI 1, A0, L
; expected-error@+1 {{expected TMS340 register}}
        ORI 1, B16
; expected-error@+1 {{expected absolute expression}}
        ANDNI unresolved, A0
