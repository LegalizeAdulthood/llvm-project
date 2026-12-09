; RUN: llvm-mc -triple=tms340 -mcpu=tms34010 -verify < %s
; RUN: llvm-mc -triple=tms340 -mcpu=tms34020 -verify < %s

; expected-error@+1 {{expected a graphics address mode}}
        FILL
; expected-error@+1 {{expected a graphics address mode}}
        FILL 0
; expected-error@+1 {{FILL mode must be L or XY}}
        FILL B
; expected-error@+1 {{FILL mode must be L or XY}}
        FILL A0
; expected-error@+1 {{expected newline}}
        FILL L, XY
