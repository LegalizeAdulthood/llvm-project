; RUN: llvm-mc -triple=tms340 -mcpu=tms34020 -verify < %s

; expected-error@+1 {{coprocessor size must be between 0 and 1}}
        CMOVGC A0,B0,2,0
; expected-error@+1 {{expected comma}}
        CMOVGC A0,B0,1
; expected-error@+1 {{coprocessor ID must be between 0 and 7}}
        CMOVGC A0,B0,1,0,8
