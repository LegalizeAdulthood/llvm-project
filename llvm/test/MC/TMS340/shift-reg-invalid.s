; RUN: llvm-mc -triple=tms340 -mcpu=tms34010 -verify %s
; RUN: llvm-mc -triple=tms340 -mcpu=tms34020 -verify %s

; expected-error@+1 {{register operands must be in the same file}}
        SLA A1, B2
; expected-error@+1 {{register operands must be in the same file}}
        SLL B3, A1
; expected-error@+1 {{register operands must be in the same file}}
        SRA B15, A3
; expected-error@+1 {{register operands must be in the same file}}
        SRL A1, B15
; expected-error@+1 {{expected TMS340 register}}
        SLA B1, B16
; expected-error@+1 {{expected TMS340 register}}
        SRL A1,
; expected-error@+1 {{expected newline}}
        SRA B1, B2, B3
