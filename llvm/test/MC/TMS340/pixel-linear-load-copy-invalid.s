; RUN: llvm-mc -triple=tms340 -mcpu=tms34010 -verify < %s
; RUN: llvm-mc -triple=tms340 -mcpu=tms34020 -verify < %s

; expected-error@+1 {{register operands must be in the same file}}
        PIXT *A0,B1
; expected-error@+1 {{register operands must be in the same file}}
        PIXT *A0,*B1
; expected-error@+1 {{expected TMS340 register}}
        PIXT *A0,5
; expected-error@+1 {{expected TMS340 register}}
        PIXT *A0,@16
; expected-error@+1 {{expected comma}}
        PIXT *A0+,A1
; expected-error@+1 {{expected comma}}
        PIXT *A0(4),*A1
; expected-error@+1 {{expected newline}}
        PIXT *A0,*A1,0
