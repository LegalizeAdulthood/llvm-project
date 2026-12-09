; RUN: llvm-mc -triple=tms340 -mcpu=tms34010 -verify < %s
; RUN: llvm-mc -triple=tms340 -mcpu=tms34020 -verify < %s

; expected-error@+1 {{expected TMS340 register}}
        GETPC 1
; expected-error@+1 {{expected TMS340 register}}
        EXGPC PC
; expected-error@+1 {{expected TMS340 register}}
        REV B16
; expected-error@+1 {{expected newline}}
        EXGPC A1, A2
