; RUN: llvm-mc -triple=tms340 -mcpu=tms34010 -verify < %s
; RUN: llvm-mc -triple=tms340 -mcpu=tms34020 -verify < %s

; expected-error@+1 {{register operands must be in the same file}}
        ADDXY A0,B1
; expected-error@+1 {{register operands must be in the same file}}
        SUBXY B15,A0
; expected-error@+1 {{register operands must be in the same file}}
        CMPXY B1,A15
; expected-error@+1 {{expected TMS340 register}}
        ADDXY 0,A0
; expected-error@+1 {{expected TMS340 register}}
        SUBXY A1,*A0
; expected-error@+1 {{expected newline}}
        CMPXY B0,B1,0
