; RUN: llvm-mc -triple=tms340 -mcpu=tms34020 -filetype=asm -verify %s

        MOVF A0,B1
; expected-error@-1 {{expected TMS34082 register}}
        MOVF RA0,RB1
; expected-error@-1 {{expected TMS340 register}}
        MOVF A0,RA10
; expected-error@-1 {{expected TMS34082 register}}
        MOVF RB0,A16
; expected-error@-1 {{expected TMS340 register}}
        MOVF A0,C
; expected-error@-1 {{MOVF cannot transfer C or CT}}
        MOVF CT,B0
; expected-error@-1 {{MOVF cannot transfer C or CT}}
        MOVF A0,RB0,5
; expected-error@-1 {{expected newline}}
