; RUN: llvm-mc -triple=tms340 -mcpu=tms34010 -verify < %s
; RUN: llvm-mc -triple=tms340 -mcpu=tms34020 -verify < %s

; expected-error@+1 {{expected TMS340 register}}
        CALL 0
; expected-error@+1 {{expected TMS340 register}}
        CALL B16
; expected-error@+1 {{expected TMS340 register}}
        CALL *A1
; expected-error@+1 {{expected newline}}
        CALL A1, 0
