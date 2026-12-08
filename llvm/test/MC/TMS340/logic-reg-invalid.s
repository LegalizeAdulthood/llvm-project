; RUN: llvm-mc -triple=tms340 -mcpu=tms34010 -verify %s
; RUN: llvm-mc -triple=tms340 -mcpu=tms34020 -verify %s

; expected-error@+1 {{register operands must be in the same file}}
        AND A1, B2
; expected-error@+1 {{register operands must be in the same file}}
        ANDN B1, A3
; expected-error@+1 {{register operands must be in the same file}}
        OR B15, A3
; expected-error@+1 {{register operands must be in the same file}}
        XOR A1, B15
; expected-error@+1 {{expected TMS340 register}}
        OR B1, B16
; expected-error@+1 {{expected TMS340 register}}
        AND 1, A0
; expected-error@+1 {{expected TMS340 register}}
        NOT
; expected-error@+1 {{expected newline}}
        NOT A0, A1
; expected-error@+1 {{expected TMS340 register}}
        CLR A16
; expected-error@+1 {{expected newline}}
        CLR B0, B1
