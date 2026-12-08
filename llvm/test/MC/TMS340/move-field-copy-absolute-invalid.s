; RUN: llvm-mc -triple=tms340 -mcpu=tms34010 -verify < %s
; RUN: llvm-mc -triple=tms340 -mcpu=tms34020 -verify < %s

; expected-error@+1 {{bit address does not fit in unsigned 32 bits}}
        MOVE @0, @4294967296
; expected-error@+1 {{bit address does not fit in unsigned 32 bits}}
        MOVE @-1, *A2+
; expected-error@+1 {{MOVE addressing mode is unsupported}}
        MOVE @0, *A2
; expected-error@+1 {{MOVE addressing mode is unsupported}}
        MOVE *A1+, @0
; expected-error@+1 {{field selector must be 0 or 1}}
        MOVE @0, *A2+, 2
