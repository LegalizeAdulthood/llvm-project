; RUN: llvm-mc -triple=tms340 -mcpu=tms34010 -verify %s
; RUN: llvm-mc -triple=tms340 -mcpu=tms34020 -verify %s

; expected-error@+1 {{register operands must be in the same file}}
        DIVS A1, B2
; expected-error@+1 {{register operands must be in the same file}}
        DIVU B1, A3
; expected-error@+1 {{register operands must be in the same file}}
        DIVU A0, B14
; expected-error@+1 {{expected TMS340 register}}
        DIVS A16, A2
; expected-error@+1 {{expected TMS340 register}}
        DIVU B1, B16
; expected-error@+1 {{expected TMS340 register}}
        DIVU 2, B1
; expected-error@+1 {{expected newline}}
        DIVS A1, A14, A15
