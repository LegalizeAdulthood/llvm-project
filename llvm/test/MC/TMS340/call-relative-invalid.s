; RUN: llvm-mc -triple=tms340 -mcpu=tms34010 -verify < %s
; RUN: llvm-mc -triple=tms340 -mcpu=tms34020 -verify < %s

; expected-error@+1 {{branch target must be aligned to 16 bits}}
        CALLR $+1
; expected-error@+1 {{relative call displacement does not fit signed 16 bits}}
        CALLR $+524320
; expected-error@+1 {{relative call displacement does not fit signed 16 bits}}
        CALLR $-524272
; expected-error@+1 {{expected newline}}
        CALLR $+32, L
