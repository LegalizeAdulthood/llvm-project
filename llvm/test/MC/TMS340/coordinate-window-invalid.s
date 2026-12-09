; RUN: llvm-mc -triple=tms340 -mcpu=tms34010 -verify < %s
; RUN: llvm-mc -triple=tms340 -mcpu=tms34020 -verify < %s

; expected-error@+1 {{register operands must be in the same file}}
        CPW A0,B6
; expected-error@+1 {{expected TMS340 register}}
        CPW *A1,A0
; expected-error@+1 {{expected TMS340 register}}
        CPW A1,*A0
; expected-error@+1 {{expected newline}}
        CPW A1,A0,B5,B6
