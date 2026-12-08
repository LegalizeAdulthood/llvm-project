; RUN: llvm-mc -triple=tms340 -mcpu=tms34010 -verify %s
; RUN: llvm-mc -triple=tms340 -mcpu=tms34020 -verify %s

; expected-error@+1 {{ADDI immediate does not fit in 32 bits}}
        ADDI 4294967296, A0
; expected-error@+1 {{SUBI immediate does not fit in 32 bits}}
        SUBI -2147483649, B0, L
; expected-error@+1 {{CMPI immediate does not fit in 32 bits}}
        CMPI 4294967296, A0, W
; expected-error@+1 {{expected W or L after SUBI destination}}
        SUBI 1, A0, Q
; expected-error@+1 {{expected W or L after CMPI destination}}
        CMPI 1, A0,
; expected-error@+1 {{expected TMS340 register}}
        ADDI 1, B16
