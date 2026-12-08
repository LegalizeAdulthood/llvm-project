; RUN: llvm-mc -triple=tms340 -mcpu=tms34010 -verify %s
; RUN: llvm-mc -triple=tms340 -mcpu=tms34020 -verify %s

; expected-error@+1 {{shift count must be non-negative}}
        SLA -1, A1
; expected-error@+1 {{shift count must be non-negative}}
        SLL -32, B2
; expected-error@+1 {{shift count must be non-negative}}
        SRA -1, B15
; expected-error@+1 {{shift count must be non-negative}}
        SRL (3 - 4), SP
; expected-error@+1 {{expected absolute expression}}
        SRA unresolved, A1
; expected-error@+1 {{expected TMS340 register}}
        SLL 1, B16
; expected-error@+1 {{expected newline}}
        SRL 4, B0, A1
