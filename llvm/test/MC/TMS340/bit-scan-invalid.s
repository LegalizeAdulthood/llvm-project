; RUN: llvm-mc -triple=tms340 -mcpu=tms34020 -verify %s

; expected-error@+1 {{register operands must be in the same file}}
        LMO A1, B2
; expected-error@+1 {{register operands must be in the same file}}
        RMO B15, A2
; expected-error@+1 {{expected TMS340 register}}
        RMO 1, A1
; expected-error@+1 {{expected TMS340 register}}
        LMO A0, B16
; expected-error@+1 {{expected newline}}
        RMO B1, B2, B3
