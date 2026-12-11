; RUN: llvm-mc -triple=tms340 -mcpu=tms34020 -filetype=asm -verify %s

; expected-error@+1 {{expected postincrement or predecrement address}}
        MOVF *A5,RA7
; expected-error@+1 {{expected postincrement or predecrement address}}
        MOVF RA7,*A5(16)
; expected-error@+1 {{coprocessor transfer count must be between 1 and 32}}
        MOVF *A5+,RA7,0
; expected-error@+1 {{coprocessor transfer count must be between 1 and 32}}
        MOVF RA7,*A5+,33
; expected-error@+1 {{register count requires postincrement addressing}}
        MOVF -*A5,RA7,A7
; expected-error@+1 {{expected absolute expression}}
        MOVF RA7,*A5+,A7
; expected-error@+1 {{MOVF cannot transfer C or CT}}
        MOVF *A5+,CT
; expected-error@+1 {{expected newline}}
        MOVF *A5+,RA7,1,3
