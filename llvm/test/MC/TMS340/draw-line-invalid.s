; RUN: llvm-mc -triple=tms340 -mcpu=tms34010 -verify < %s
; RUN: llvm-mc -triple=tms340 -mcpu=tms34020 -verify < %s

; expected-error@+1 {{line drawing algorithm must be 0 or 1}}
        LINE -1
; expected-error@+1 {{line drawing algorithm must be 0 or 1}}
        LINE 2
; expected-error@+1 {{expected absolute expression}}
        LINE mode
; expected-error@+1 {{expected newline}}
        LINE 1,0
