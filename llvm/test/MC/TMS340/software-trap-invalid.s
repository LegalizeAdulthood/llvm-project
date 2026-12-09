; RUN: llvm-mc -triple=tms340 -mcpu=tms34010 -verify < %s
; RUN: llvm-mc -triple=tms340 -mcpu=tms34020 -verify < %s

; expected-error@+1 {{trap selector must be between 0 and 31}}
        TRAP -1
; expected-error@+1 {{trap selector must be between 0 and 31}}
        TRAP 32
; expected-error@+1 {{expected absolute expression}}
        TRAP level
; expected-error@+1 {{expected newline}}
        TRAP 1, 0
