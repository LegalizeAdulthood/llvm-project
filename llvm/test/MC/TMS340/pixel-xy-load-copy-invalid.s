; RUN: llvm-mc -triple=tms340 -mcpu=tms34010 -verify < %s
; RUN: llvm-mc -triple=tms340 -mcpu=tms34020 -verify < %s

; expected-error@+1 {{register operands must be in the same file}}
        PIXT *A1.XY,B0
; expected-error@+1 {{register operands must be in the same file}}
        PIXT *A0.XY,*B0.XY
; expected-error@+1 {{unsupported PIXT addressing combination}}
        PIXT *A0,*A1.XY
; expected-error@+1 {{unsupported PIXT addressing combination}}
        PIXT *A0.XY,*A1
; expected-error@+1 {{'.XY' requires an indirect PIXT operand}}
        PIXT *A0.XY,A1.XY
; expected-error@+1 {{expected comma}}
        PIXT *A0.XY+,A1
; expected-error@+1 {{expected newline}}
        PIXT *A0.XY,*A1.XY,0
