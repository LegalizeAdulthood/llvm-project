; RUN: llvm-mc -triple=tms340 -mcpu=tms34020 -verify < %s

; expected-error@+1 {{expected TMS340 register}}
        CVDXYL 0
; expected-error@+1 {{expected TMS340 register}}
        CVDXYL *A0
; expected-error@+1 {{expected newline}}
        CVDXYL A0,A1
