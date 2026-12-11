; RUN: llvm-mc -triple=tms340 -mcpu=tms34020 -filetype=asm -verify %s

; expected-error@+1 {{expected postincrement or predecrement address}}
        MOVD *A5,RA7
; expected-error@+1 {{expected postincrement or predecrement address}}
        MOVD RA7,@16
; expected-error@+1 {{coprocessor transfer count must be between 1 and 16}}
        MOVD *A5+,RA7,0
; expected-error@+1 {{coprocessor transfer count must be between 1 and 16}}
        MOVD RA7,*A5+,17
; expected-error@+1 {{register count requires postincrement addressing}}
        MOVD -*A5,RA7,A7
; expected-error@+1 {{expected absolute expression}}
        MOVD RA7,*A5+,A7
; expected-error@+1 {{MOVD cannot transfer C or CT}}
        MOVD C,-*A5
