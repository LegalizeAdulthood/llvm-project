; RUN: llvm-mc -triple=tms340 -mcpu=tms34010 -verify < %s
; RUN: llvm-mc -triple=tms340 -mcpu=tms34020 -verify < %s

; expected-error@+1 {{register operands must be in the same file}}
        MOVE A0, *B1
; expected-error@+1 {{register operands must be in the same file}}
        MOVE *B0, A1, 1
; expected-error@+1 {{register operands must be in the same file}}
        MOVE *A15, *B15, 0

; expected-error@+1 {{field selector must be 0 or 1}}
        MOVE A0, *A1, -1
; expected-error@+1 {{field selector must be 0 or 1}}
        MOVE *B0, B1, 2
; expected-error@+1 {{expected absolute expression}}
        MOVE *A0, *A1, field

; expected-error@+1 {{expected newline}}
        MOVE *A0, *A1, 0, 1
; expected-error@+1 {{expected newline}}
        MOVE A0, A1, 0
