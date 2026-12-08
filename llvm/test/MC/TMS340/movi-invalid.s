; RUN: llvm-mc -triple=tms340 -mcpu=tms34010 -verify < %s
; RUN: llvm-mc -triple=tms340 -mcpu=tms34020 -verify < %s

; expected-error@+1 {{MOVI immediate does not fit in 32 bits}}
        MOVI 4294967296, A0
; expected-error@+1 {{MOVI immediate does not fit in 32 bits}}
        MOVI -2147483649, B0, L
; expected-error@+1 {{expected W or L after MOVI destination}}
        MOVI 1, A0, Q
; expected-error@+1 {{expected W or L after MOVI destination}}
        MOVI 1, A0,
; expected-error@+1 {{expected TMS340 register}}
        MOVI 1, B16
