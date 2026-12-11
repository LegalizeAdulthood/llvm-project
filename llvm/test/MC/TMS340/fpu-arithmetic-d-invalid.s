; RUN: llvm-mc -triple=tms340 -mcpu=tms34020 -filetype=asm -verify %s

; expected-error@+1 {{source registers must be in opposite FPU banks}}
        SUBD RA1,RA2,RB1
; expected-error@+1 {{source registers must be in opposite FPU banks}}
        MPYD RB1,RB2,RA1
; expected-error@+1 {{division requires the RA source before the RB source}}
        DIVD RB1,RA1,RA2
; expected-error@+1 {{division requires the RA source before the RB source}}
        DIVD CT,RA5,C
; expected-error@+1 {{division requires the RA source before the RB source}}
        DIVD RB6,C,CT
; expected-error@+1 {{cannot use both C and CT as source registers}}
        SUBD C,CT,RA1
; expected-error@+1 {{expected TMS34082 register}}
        MPYD RA0,RB0,STATUS
