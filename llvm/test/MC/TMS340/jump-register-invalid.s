; RUN: llvm-mc -triple=tms340 -mcpu=tms34010 -verify < %s
; RUN: llvm-mc -triple=tms340 -mcpu=tms34020 -verify < %s

; expected-error@+1 {{expected TMS340 register}}
        JUMP 0
; expected-error@+1 {{expected TMS340 register}}
        JUMP B16
; expected-error@+1 {{expected TMS340 register}}
        JUMP *A0
; expected-error@+1 {{expected newline}}
        JUMP A0, A1
