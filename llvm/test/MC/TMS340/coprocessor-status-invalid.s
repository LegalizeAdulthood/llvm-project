; RUN: llvm-mc -triple=tms340 -mcpu=tms34020 -verify < %s

; expected-error@+1 {{coprocessor command must be between 0 and 2097151}}
        CMOVCS 2097152
; expected-error@+1 {{coprocessor ID must be between 0 and 7}}
        CMOVCS 0,8
; expected-error@+1 {{expected newline}}
        CMOVCS 0,1,0
