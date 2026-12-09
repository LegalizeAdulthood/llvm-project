; RUN: llvm-mc -triple=tms340 -mcpu=tms34020 -verify < %s

; expected-error@+1 {{ADDXYI immediate does not fit in 32 bits}}
        ADDXYI -2147483649,A0
; expected-error@+1 {{ADDXYI immediate does not fit in 32 bits}}
        ADDXYI 4294967296,A0
; expected-error@+1 {{expected absolute expression}}
        ADDXYI target,A0
; expected-error@+1 {{expected TMS340 register}}
        ADDXYI 0,*A0
; expected-error@+1 {{expected newline}}
        ADDXYI 0,A0,W
