; RUN: llvm-mc -triple=tms340 -mcpu=tms34010 -verify < %s
; RUN: llvm-mc -triple=tms340 -mcpu=tms34020 -verify < %s

; expected-error@+1 {{register operands must be in the same file}}
        PIXT A0,*B1.XY
; expected-error@+1 {{register operands must be in the same file}}
        PIXT B0,*A15.XY
; expected-error@+1 {{'.XY' requires an indirect PIXT operand}}
        PIXT A0,A1.XY
; expected-error@+1 {{expected TMS340 register}}
        PIXT A0,*B16.XY
; expected-error@+1 {{expected newline}}
        PIXT A0,*A1.XY+
; expected-error@+1 {{expected newline}}
        PIXT A0,*A1.XY(4)
