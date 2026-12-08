; RUN: llvm-mc -triple=tms340 -mcpu=tms34010 -verify < %s
; RUN: llvm-mc -triple=tms340 -mcpu=tms34020 -verify < %s

; expected-error@+1 {{field size must be between 1 and 32}}
        SETF 0, 0
; expected-error@+1 {{field size must be between 1 and 32}}
        SETF 33, 0
; expected-error@+1 {{field extension must be 0 or 1}}
        SETF 16, -1
; expected-error@+1 {{field extension must be 0 or 1}}
        SETF 16, 2
; expected-error@+1 {{field selector must be 0 or 1}}
        SETF 16, 1, 2
; expected-error@+1 {{field selector must be 0 or 1}}
        EXGF A0, -1
; expected-error@+1 {{expected absolute expression}}
        EXGF A0, field
; expected-error@+1 {{expected TMS340 register}}
        EXGF B16
