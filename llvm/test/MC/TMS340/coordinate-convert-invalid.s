; RUN: llvm-mc -triple=tms340 -mcpu=tms34010 -verify < %s
; RUN: llvm-mc -triple=tms340 -mcpu=tms34020 -verify < %s

; expected-error@+1 {{register operands must be in the same file}}
        CVXYL A0,B1
; expected-error@+1 {{expected TMS340 register}}
        CVXYL *A0,A1
; expected-error@+1 {{expected TMS340 register}}
        CVXYL A0,32
; expected-error@+1 {{expected newline}}
        CVXYL A0,A1,B4
