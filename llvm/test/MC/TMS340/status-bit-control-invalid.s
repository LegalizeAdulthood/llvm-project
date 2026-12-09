; RUN: llvm-mc -triple=tms340 -mcpu=tms34010 -verify < %s
; RUN: llvm-mc -triple=tms340 -mcpu=tms34020 -verify < %s

; expected-error@+1 {{expected newline}}
        DINT 0
; expected-error@+1 {{expected newline}}
        EINT SP
; expected-error@+1 {{expected newline}}
        CLRC 0
; expected-error@+1 {{expected newline}}
        SETC A1
