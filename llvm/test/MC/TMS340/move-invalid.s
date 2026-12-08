; RUN: llvm-mc -triple=tms340 -mcpu=tms34010 -verify < %s
; RUN: llvm-mc -triple=tms340 -mcpu=tms34020 -verify < %s

; expected-error@+1 {{expected TMS340 register}}
        MOVE A16, B0
; expected-error@+1 {{expected TMS340 register}}
        MOVE A0, B16
; expected-error@+1 {{expected TMS340 register}}
        MOVE A0, 1
