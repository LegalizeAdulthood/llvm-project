; RUN: llvm-mc -triple=tms340 -mcpu=tms34020 -verify < %s

; expected-error@+1 {{expected a graphics address mode}}
        PFILL
; expected-error@+1 {{expected XY as the fill mode}}
        PFILL L
; expected-error@+1 {{expected XY as the fill mode}}
        TFILL A0
; expected-error@+1 {{expected newline}}
        TFILL XY,1
