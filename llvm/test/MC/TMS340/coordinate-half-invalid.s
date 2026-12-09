; RUN: llvm-mc -triple=tms340 -mcpu=tms34010 -verify < %s
; RUN: llvm-mc -triple=tms340 -mcpu=tms34020 -verify < %s

; expected-error@+1 {{register operands must be in the same file}}
        MOVX A0,B0
; expected-error@+1 {{register operands must be in the same file}}
        MOVY A15,B0
; expected-error@+1 {{expected TMS340 register}}
        MOVX *A0,A1
; expected-error@+1 {{expected TMS340 register}}
        MOVY A0,16
; expected-error@+1 {{expected newline}}
        MOVY A0,A1,0
