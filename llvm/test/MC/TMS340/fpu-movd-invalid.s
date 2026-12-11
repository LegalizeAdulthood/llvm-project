; RUN: llvm-mc -triple=tms340 -mcpu=tms34020 -filetype=asm -verify %s

; expected-error@+1 {{expected TMS340 register}}
        MOVD A5,RA7
; expected-error@+1 {{expected comma}}
        MOVD RA7,A5
; expected-error@+1 {{expected TMS34082 register}}
        MOVD A5,A6,RA10
; expected-error@+1 {{expected TMS340 register}}
        MOVD RA7,A5,A16
; expected-error@+1 {{MOVD cannot transfer C or CT}}
        MOVD C,A5,A6
; expected-error@+1 {{MOVD cannot transfer C or CT}}
        MOVD A5,A6,CT
; expected-error@+1 {{expected newline}}
        MOVD RA7,A5,A6,3
