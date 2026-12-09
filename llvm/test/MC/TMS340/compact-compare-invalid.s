; RUN: llvm-mc -triple=tms340 -mcpu=tms34020 -verify < %s

; expected-error@+1 {{expected an immediate in the range [1, 32]}}
        CMPK 0,A0
; expected-error@+1 {{expected an immediate in the range [1, 32]}}
        CMPK -1,A0
; expected-error@+1 {{expected an immediate in the range [1, 32]}}
        CMPK 33,B0
; expected-error@+1 {{expected absolute expression}}
        CMPK value,A0
; expected-error@+1 {{expected TMS340 register}}
        CMPK 1,*A0
; expected-error@+1 {{expected newline}}
        CMPK 1,A0,0
