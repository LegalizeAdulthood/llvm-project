; RUN: llvm-mc -triple=tms340 -mcpu=tms34020 -verify < %s

; expected-error@+1 {{expected postincrement or predecrement address}}
        CMOVCM *A0,1,0,0
; expected-error@+1 {{coprocessor transfer count must be between 1 and 32}}
        CMOVCM *A0+,0,0,0
; expected-error@+1 {{coprocessor transfer count must be between 1 and 32}}
        CMOVCM -*B0,33,0,0
; expected-error@+1 {{coprocessor transfer count must be between 1 and 16}}
        CMOVCM *B0+,17,1,0
; expected-error@+1 {{coprocessor size must be between 0 and 1}}
        CMOVCM *A0+,1,2,0
