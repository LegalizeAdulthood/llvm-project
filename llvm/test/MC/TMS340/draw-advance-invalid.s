; RUN: llvm-mc -triple=tms340 -mcpu=tms34010 -verify < %s
; RUN: llvm-mc -triple=tms340 -mcpu=tms34020 -verify < %s

; expected-error@+1 {{register operands must be in the same file}}
        DRAV A0,B1
; expected-error@+1 {{register operands must be in the same file}}
        DRAV B15,A0
; expected-error@+1 {{expected TMS340 register}}
        DRAV *A1,A0
; expected-error@+1 {{expected TMS340 register}}
        DRAV A1,*A0.XY
; expected-error@+1 {{expected newline}}
        DRAV A1,A0,0
