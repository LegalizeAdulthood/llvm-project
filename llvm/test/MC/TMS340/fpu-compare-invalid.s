; RUN: llvm-mc -triple=tms340 -mcpu=tms34020 -filetype=asm -verify %s

; expected-error@+1 {{comparison requires the RA source before the RB source}}
        CMPD RB6,RA5
; expected-error@+1 {{comparison requires the RA source before the RB source}}
        CMPF CT,RA5
; expected-error@+1 {{source registers must be in opposite FPU banks}}
        CMPF RA5,RA6
; expected-error@+1 {{cannot use both C and CT as source registers}}
        CMPD C,CT
; expected-error@+1 {{expected newline}}
        CMPF RA5,RB6,RB7
; expected-error@+1 {{expected newline}}
        GETCST 3
