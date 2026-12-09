; RUN: llvm-mc -triple=tms340 -mcpu=tms34020 -verify < %s

; expected-error@+1 {{coprocessor size must be between 0 and 1}}
        CEXEC 2,0
; expected-error@+1 {{coprocessor command must be between 0 and 2097151}}
        CEXEC 0,-1
; expected-error@+1 {{coprocessor command must be between 0 and 2097151}}
        CEXEC 0,2097152
; expected-error@+1 {{expected absolute expression}}
        CEXEC 0,target
; expected-error@+1 {{coprocessor ID must be between 0 and 7}}
        CEXEC 0,0,8
; expected-error@+1 {{expected L as the CEXEC length}}
        CEXEC 0,0,1,W
; expected-error@+1 {{coprocessor ID must be between 0 and 7}}
        .coproc -1
; expected-error@+1 {{expected newline}}
        .coproc 1,2
