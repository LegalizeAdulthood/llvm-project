; RUN: llvm-mc -triple=tms340 -mcpu=tms34020 -verify < %s

; expected-error@+1 {{unknown token in expression}}
        FLINE
; expected-error@+1 {{line drawing algorithm must be 0 or 1}}
        FLINE 2
; expected-error@+1 {{expected newline}}
        FLINE 0,1
