; RUN: llvm-mc -triple=tms340 -mcpu=tms34020 -verify < %s

; expected-error@+1 {{long trap selector must be between -32768 and 32767}}
        TRAPL -32769
; expected-error@+1 {{long trap selector must be between -32768 and 32767}}
        TRAPL 32768
; expected-error@+1 {{expected absolute expression}}
        TRAPL vector
; expected-error@+1 {{expected newline}}
        TRAPL 0, 1
