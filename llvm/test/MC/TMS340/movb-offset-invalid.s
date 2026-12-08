; RUN: llvm-mc -triple=tms340 -mcpu=tms34010 -verify %s
; RUN: llvm-mc -triple=tms340 -mcpu=tms34020 -verify %s

; expected-error@+1 {{displacement does not fit in signed 16 bits}}
        MOVB A0, *A1(32768)
; expected-error@+1 {{displacement does not fit in signed 16 bits}}
        MOVB *B0(-32769), B1
; expected-error@+1 {{expected absolute expression}}
        MOVB A0, *A1(unresolved)
; expected-error@+1 {{expected ')'}}
        MOVB A0, *A1(3
; expected-error@+1 {{register operands must be in the same file}}
        MOVB *A0(1), B1
; expected-error@+1 {{register operands must be in the same file}}
        MOVB A0, *B1(1)
