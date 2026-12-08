; RUN: llvm-mc -triple=tms340 -mcpu=tms34010 -verify %s
; RUN: llvm-mc -triple=tms340 -mcpu=tms34020 -verify %s

; expected-error@+1 {{register operands must be in the same file}}
        BTST A1, B2
; expected-error@+1 {{register operands must be in the same file}}
        BTST B15, A2
; expected-error@+1 {{bit index must be non-negative}}
        BTST -1, A1
; expected-error@+1 {{expected absolute expression}}
        BTST unresolved, A1
; expected-error@+1 {{expected TMS340 register}}
        BTST 1, B16
; expected-error@+1 {{expected newline}}
        BTST A1, A2, A3
