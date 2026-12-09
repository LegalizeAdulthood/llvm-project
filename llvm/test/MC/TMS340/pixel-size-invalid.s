; RUN: llvm-mc -triple=tms340 -mcpu=tms34020 -verify < %s

; expected-error@+1 {{expected TMS340 register}}
        GETPS *A0
; expected-error@+1 {{expected TMS340 register}}
        EXGPS 32
; expected-error@+1 {{expected TMS340 register}}
        RPIX B16
; expected-error@+1 {{expected newline}}
        RPIX A0,4
