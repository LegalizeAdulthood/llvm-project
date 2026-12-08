; RUN: llvm-mc -triple=tms340 -mcpu=tms34010 -verify < %s
; RUN: llvm-mc -triple=tms340 -mcpu=tms34020 -verify < %s

; expected-error@+1 {{displacement does not fit in signed 16 bits}}
        MOVE A1, *A2(-32769)
; expected-error@+1 {{displacement does not fit in signed 16 bits}}
        MOVE *A1(32768), A2
; expected-error@+1 {{expected absolute expression}}
        MOVE *A1(offset), A2
; expected-error@+1 {{register operands must be in the same file}}
        MOVE A1, *B2(0)
; expected-error@+1 {{field selector must be 0 or 1}}
        MOVE *B1(0), B2, 2
