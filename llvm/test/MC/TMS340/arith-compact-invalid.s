; RUN: llvm-mc -triple=tms340 -mcpu=tms34010 -verify < %s
; RUN: llvm-mc -triple=tms340 -mcpu=tms34020 -verify < %s

; expected-error@+1 {{expected an immediate in the range [1, 32]}}
        ADDK 0, A0
; expected-error@+1 {{expected an immediate in the range [1, 32]}}
        ADDK 33, B0
; expected-error@+1 {{expected an immediate in the range [1, 32]}}
        SUBK 0, B14
; expected-error@+1 {{expected an immediate in the range [1, 32]}}
        SUBK -1, A14
; expected-error@+1 {{expected an immediate in the range [1, 32]}}
        SUBK 33, A0
; expected-error@+1 {{expected TMS340 register}}
        ADDK 1, A16
; expected-error@+1 {{expected TMS340 register}}
        INC 1, B0
; expected-error@+1 {{expected newline}}
        DEC B0, A0
