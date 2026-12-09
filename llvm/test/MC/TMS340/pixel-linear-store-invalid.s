; RUN: llvm-mc -triple=tms340 -mcpu=tms34010 -verify < %s
; RUN: llvm-mc -triple=tms340 -mcpu=tms34020 -verify < %s

; expected-error@+1 {{PIXT requires at least one indirect operand}}
        PIXT A0,A1
; expected-error@+1 {{register operands must be in the same file}}
        PIXT A0,*B1
; expected-error@+1 {{register operands must be in the same file}}
        PIXT A15,*B1
; expected-error@+1 {{expected TMS340 register}}
        PIXT 5,*A1
; expected-error@+1 {{expected TMS340 register}}
        PIXT A0,*16
; expected-error@+1 {{expected newline}}
        PIXT A0,*A1+
; expected-error@+1 {{expected newline}}
        PIXT A0,*A1(4)
