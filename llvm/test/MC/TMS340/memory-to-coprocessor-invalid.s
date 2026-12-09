; RUN: llvm-mc -triple=tms340 -mcpu=tms34020 -verify < %s

; expected-error@+1 {{expected postincrement or predecrement address}}
        CMOVMC *A0,1,0,0
; expected-error@+1 {{coprocessor transfer count must be between 1 and 16}}
        CMOVMC -*A0,0,1,0
; expected-error@+1 {{coprocessor transfer count must be between 1 and 32}}
        CMOVMC *B0+,33,0,0
; expected-error@+1 {{coprocessor command must be between 0 and 2097151}}
        CMOVMC *B0+,1,0,2097152
