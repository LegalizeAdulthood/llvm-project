; RUN: llvm-mc -triple=tms340 -mcpu=tms34010 -verify %s
; RUN: llvm-mc -triple=tms340 -mcpu=tms34020 -verify %s

; expected-error@+1 {{register operands must be in the same file}}
        RL A1, B2
; expected-error@+1 {{register operands must be in the same file}}
        RL B15, A2
; expected-error@+1 {{shift count must be non-negative}}
        RL -1, A1
; expected-error@+1 {{expected absolute expression}}
        RL unresolved, A1
; expected-error@+1 {{expected TMS340 register}}
        RL 1, B16
; expected-error@+1 {{expected newline}}
        RL A1, A2, A3
