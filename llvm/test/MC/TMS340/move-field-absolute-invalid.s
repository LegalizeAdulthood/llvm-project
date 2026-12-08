; RUN: llvm-mc -triple=tms340 -mcpu=tms34010 -verify < %s
; RUN: llvm-mc -triple=tms340 -mcpu=tms34020 -verify < %s

; expected-error@+1 {{bit address does not fit in unsigned 32 bits}}
        MOVE A1, @-1
; expected-error@+1 {{bit address does not fit in unsigned 32 bits}}
        MOVE @4294967296, A2
; expected-error@+1 {{field selector must be 0 or 1}}
        MOVE @0, A2, 2
