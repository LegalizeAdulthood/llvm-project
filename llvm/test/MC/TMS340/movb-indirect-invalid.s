; RUN: llvm-mc -triple=tms340 -mcpu=tms34010 -verify %s
; RUN: llvm-mc -triple=tms340 -mcpu=tms34020 -verify %s

; expected-error@+1 {{MOVB requires a memory operand}}
        MOVB A1, A2
; expected-error@+1 {{register operands must be in the same file}}
        MOVB A1, *B2
; expected-error@+1 {{register operands must be in the same file}}
        MOVB *B1, A2
; expected-error@+1 {{register operands must be in the same file}}
        MOVB *A15, *B2
; expected-error@+1 {{expected TMS340 register}}
        MOVB *B16, A1
; expected-error@+1 {{expected TMS340 register}}
        MOVB *A1, *
; expected-error@+1 {{expected comma}}
        MOVB *A1 *A2
; expected-error@+1 {{expected newline}}
        MOVB *A1, A2, 1
