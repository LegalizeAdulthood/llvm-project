; RUN: llvm-mc -triple=tms340 -mcpu=tms34010 -verify < %s
; RUN: llvm-mc -triple=tms340 -mcpu=tms34020 -verify < %s

; expected-error@+1 {{expected newline}}
        PUSHST SP
; expected-error@+1 {{expected newline}}
        POPST 0
