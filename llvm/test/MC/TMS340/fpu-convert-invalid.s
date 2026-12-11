; RUN: llvm-mc -triple=tms340 -mcpu=tms34020 -filetype=asm -verify %s

; expected-error@+1 {{conversion requires an RA source}}
        CVDF RB5,RA7
; expected-error@+1 {{integer conversion cannot use C or CT}}
        CVIF C,RB7
; expected-error@+1 {{integer conversion cannot use C or CT}}
        CVID RA5,CT
; expected-error@+1 {{expected TMS34082 register}}
        CVFI RA5,CONFIG
; expected-error@+1 {{expected TMS34082 register}}
        CVFD A5,RA5,RB7
; expected-error@+1 {{expected newline}}
        CVDI RA5,RB7,2
