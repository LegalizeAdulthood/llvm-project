; RUN: llvm-mc -triple=tms340 -mcpu=tms34020 -verify < %s

; expected-error@+1 {{expected '*' before SWAPF source}}
        SWAPF A0,A1,0
; expected-error@+1 {{expected '*' before SWAPF source}}
        SWAPF @16,A1
; expected-error@+1 {{expected comma}}
        SWAPF *A0+,A1,0
; expected-error@+1 {{expected comma}}
        SWAPF *A0(4),A1,0
; expected-error@+1 {{expected TMS340 register}}
        SWAPF *A0,*A1,0
; expected-error@+1 {{register operands must be in the same file}}
        SWAPF *A0,B1,0
; expected-error@+1 {{register operands must be in the same file}}
        SWAPF *A15,B1
; expected-error@+1 {{SWAPF requires field selector 0}}
        SWAPF *A0,A1,1
; expected-error@+1 {{SWAPF requires field selector 0}}
        SWAPF *A0,A1,2
; expected-error@+1 {{expected absolute expression}}
        SWAPF *A0,A1,selector
; expected-error@+1 {{expected newline}}
        SWAPF *A0,A1,0,0
