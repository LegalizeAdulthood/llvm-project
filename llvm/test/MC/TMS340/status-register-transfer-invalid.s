; RUN: llvm-mc -triple=tms340 -mcpu=tms34010 -verify < %s
; RUN: llvm-mc -triple=tms340 -mcpu=tms34020 -verify < %s

; expected-error@+1 {{expected TMS340 register}}
        GETST B16
; expected-error@+1 {{expected TMS340 register}}
        GETST ST
; expected-error@+1 {{expected TMS340 register}}
        PUTST *A0
; expected-error@+1 {{expected newline}}
        PUTST A1, B1
