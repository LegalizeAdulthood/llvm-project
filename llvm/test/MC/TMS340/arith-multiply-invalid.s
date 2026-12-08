; RUN: llvm-mc -triple=tms340 -mcpu=tms34010 -verify %s
; RUN: llvm-mc -triple=tms340 -mcpu=tms34020 -verify %s

; expected-error@+1 {{register operands must be in the same file}}
        MPYS A1, B2
; expected-error@+1 {{register operands must be in the same file}}
        MPYU B1, A3
; expected-error@+1 {{register operands must be in the same file}}
        MPYS A15, B2
; expected-error@+1 {{expected TMS340 register}}
        MPYS A16, A2
; expected-error@+1 {{expected TMS340 register}}
        MPYU B1, B16
; expected-error@+1 {{expected TMS340 register}}
        MPYU 2, B1
; expected-error@+1 {{expected newline}}
        MPYU A1, A0, A1
