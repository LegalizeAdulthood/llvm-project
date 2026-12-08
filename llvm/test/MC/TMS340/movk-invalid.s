; RUN: llvm-mc -triple=tms340 -mcpu=tms34010 -verify < %s
; RUN: llvm-mc -triple=tms340 -mcpu=tms34020 -verify < %s

; expected-error@+1 {{expected an immediate in the range [1, 32]}}
        MOVK 0, B3
; expected-error@+1 {{expected an immediate in the range [1, 32]}}
        MOVK 33, B3
