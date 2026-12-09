; RUN: llvm-mc -triple=tms340 -mcpu=tms34020 -verify < %s

; expected-error@+1 {{coprocessor size must be between 0 and 1}}
        CMOVCG A0,B0,2,0,0
; expected-error@+1 {{coprocessor ID must be between 0 and 7}}
        CMOVCG A0,B0,2,8
; expected-error@+1 {{coprocessor ID must be between 0 and 7}}
        CMOVCG A0,B0,1,0,8
