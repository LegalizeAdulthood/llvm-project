; RUN: llvm-mc -triple=tms340 -mcpu=tms34020 -verify < %s

; expected-error@+1 {{register operands must be in the same file}}
        CVSXYL A0,B1
; expected-error@+1 {{expected TMS340 register}}
        CVSXYL *B0,B1
; expected-error@+1 {{expected TMS340 register}}
        CVMXYL *A0
; expected-error@+1 {{expected newline}}
        CVMXYL A0,A1
