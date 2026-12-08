; RUN: llvm-mc -triple=tms340 -mcpu=tms34010 -verify < %s
; RUN: llvm-mc -triple=tms340 -mcpu=tms34020 -verify < %s

; expected-error@+1 {{MOVE indirect copies require matching address updates}}
        MOVE -*A1, *A2
; expected-error@+1 {{MOVE indirect copies require matching address updates}}
        MOVE *A1, -*A2, 1
; expected-error@+1 {{MOVE indirect copies require matching address updates}}
        MOVE -*A1, *A2+, 0
; expected-error@+1 {{MOVE indirect copies require matching address updates}}
        MOVE *A1+, -*A2, 0

; expected-error@+1 {{register operands must be in the same file}}
        MOVE A0, -*B1
; expected-error@+1 {{register operands must be in the same file}}
        MOVE -*B0, A1, 1
; expected-error@+1 {{register operands must be in the same file}}
        MOVE -*A15, -*B15, 0

; expected-error@+1 {{field selector must be 0 or 1}}
        MOVE A0, -*A1, 2
; expected-error@+1 {{field selector must be 0 or 1}}
        MOVE -*B0, B1, -1

; expected-error@+1 {{expected '*' after '-'}}
        MOVE A0, -A1
; expected-error@+1 {{expected newline}}
        MOVE A0, -*A1+
; expected-error@+1 {{MOVB does not support postincrement or predecrement}}
        MOVB A0, -*A1
