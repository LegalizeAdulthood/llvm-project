; RUN: llvm-mc -triple=tms340 -mcpu=tms34020 -filetype=asm -verify %s

; expected-error@+1 {{source registers must be in opposite FPU banks}}
        ADDF RA1,RA2,RB0
; expected-error@+1 {{source registers must be in opposite FPU banks}}
        ADDF RB1,RB2,RA0
; expected-error@+1 {{cannot use both C and CT as source registers}}
        ADDF C,CT,RA0
; expected-error@+1 {{expected TMS34082 register}}
        ADDF RA10,RB0,RB1
; expected-error@+1 {{expected TMS34082 register}}
        ADDF RA0,RB0,A1
; expected-error@+1 {{expected TMS34082 register}}
        ADDF 1,RB0,RB1
; expected-error@+1 {{source registers must be in opposite FPU banks}}
        ADDD RB1,RB2,RA0
; expected-error@+1 {{cannot use both C and CT as source registers}}
        ADDD CT,C,RA0
; expected-error@+1 {{expected TMS34082 register}}
        ADDD RA0,RB0,STATUS
