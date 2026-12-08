; RUN: llvm-mc -triple=tms340 -mcpu=tms34010 -verify %s
; RUN: llvm-mc -triple=tms340 -mcpu=tms34020 -verify %s

; expected-error@+1 {{MOVB displaced copies require an offset on each operand}}
        MOVB *A1(0), *A2
; expected-error@+1 {{MOVB displaced copies require an offset on each operand}}
        MOVB *A1, *A2(0)
; expected-error@+1 {{displacement does not fit in signed 16 bits}}
        MOVB *A1(32768), *A2(0)
; expected-error@+1 {{displacement does not fit in signed 16 bits}}
        MOVB *B1(0), *B2(-32769)
; expected-error@+1 {{expected absolute expression}}
        MOVB *A1(unresolved), *A2(0)
; expected-error@+1 {{expected absolute expression}}
        MOVB *A1(0), *A2(unresolved)
; expected-error@+1 {{expected ')'}}
        MOVB *A1(0), *A2(9
; expected-error@+1 {{register operands must be in the same file}}
        MOVB *A15(0), *B2(1)
; expected-error@+1 {{register operands must be in the same file}}
        MOVB *B1(1), *A2(0)
