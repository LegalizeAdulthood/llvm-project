; RUN: llvm-mc -triple=tms340 -mcpu=tms34010 -verify < %s
; RUN: llvm-mc -triple=tms340 -mcpu=tms34020 -verify < %s

; expected-error@+1 {{return cleanup count must be between 0 and 31 words}}
        RETS -1
; expected-error@+1 {{return cleanup count must be between 0 and 31 words}}
        RETS 32
; expected-error@+1 {{expected absolute expression}}
        RETS count
; expected-error@+1 {{expected newline}}
        RETS 1, 0
