; RUN: llvm-mc -triple=tms340 -mcpu=tms34020 -verify < %s

; expected-error@+1 {{expected TMS340 register}}
        CMOVGC *A0,0
; expected-error@+1 {{expected comma}}
        CMOVGC A0
; expected-error@+1 {{coprocessor command must be between 0 and 2097151}}
        CMOVGC A0,-1
; expected-error@+1 {{coprocessor ID must be between 0 and 7}}
        CMOVGC B0,0,8
