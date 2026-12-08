; RUN: llvm-mc -triple=tms340 -mcpu=tms34010 -verify < %s
; RUN: llvm-mc -triple=tms340 -mcpu=tms34020 -verify < %s

; expected-error@+1 {{field selector must be 0 or 1}}
        SEXT A0, 2
; expected-error@+1 {{field selector must be 0 or 1}}
        ZEXT B1, -1
; expected-error@+1 {{expected absolute expression}}
        ZEXT B1, field
; expected-error@+1 {{expected TMS340 register}}
        SEXT A16
; expected-error@+1 {{expected newline}}
        ZEXT B1, 0, 1
