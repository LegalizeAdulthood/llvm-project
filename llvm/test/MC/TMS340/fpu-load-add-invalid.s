; RUN: llvm-mc -triple=tms340 -mcpu=tms34020 -filetype=asm -verify %s

; expected-error@+1 {{ADDD does not support loading two host registers}}
        ADDD A5,A6,RA5,RB6,RB7
; expected-error@+1 {{expected TMS340 register}}
        ADDF A5,RA5,RA5,RB6,RB7
; expected-error@+1 {{source registers must be in opposite FPU banks}}
        ADDF A5,A6,RA5,RA6,RB7
; expected-error@+1 {{load-and-add cannot use C or CT as source registers}}
        ADDF A5,A6,C,RB6,RB7
; expected-error@+1 {{load-and-add cannot use C or CT as source registers}}
        ADDF A5,A6,RA5,CT,RB7
; expected-error@+1 {{expected comma}}
        ADDF A5,A6,RA5,RB6
