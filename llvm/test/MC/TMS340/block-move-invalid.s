; RUN: llvm-mc -triple=tms340 -mcpu=tms34020 -verify < %s

; expected-error@+1 {{BLMOVE source flag must be 0 or 1}}
        BLMOVE 2,0
; expected-error@+1 {{BLMOVE source flag must be 0 or 1}}
        BLMOVE -1,0
; expected-error@+1 {{BLMOVE destination flag must be 0 or 1}}
        BLMOVE 0,2
; expected-error@+1 {{BLMOVE destination flag must be 0 or 1}}
        BLMOVE 0,-1
; expected-error@+1 {{expected comma}}
        BLMOVE 0
; expected-error@+1 {{expected absolute expression}}
        BLMOVE label,1
; expected-error@+1 {{expected newline}}
        BLMOVE 0,1,0
