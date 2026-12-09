; RUN: llvm-mc -triple=tms340 -mcpu=tms34010 -verify < %s
; RUN: llvm-mc -triple=tms340 -mcpu=tms34020 -verify < %s

; expected-error@+1 {{bit address does not fit in unsigned 32 bits}}
        CALLA -1
; expected-error@+1 {{bit address does not fit in unsigned 32 bits}}
        CALLA 4294967296
; expected-error@+1 {{expected newline}}
        CALLA 0, 1
