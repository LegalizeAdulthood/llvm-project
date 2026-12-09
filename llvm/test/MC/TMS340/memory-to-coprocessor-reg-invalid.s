; RUN: llvm-mc -triple=tms340 -mcpu=tms34020 -verify < %s

; expected-error@+1 {{register count requires postincrement addressing}}
        CMOVMC -*A0,B0,1,0
; expected-error@+1 {{coprocessor size must be between 0 and 1}}
        CMOVMC *A0+,B0,2,0
; expected-error@+1 {{coprocessor ID must be between 0 and 7}}
        CMOVMC *A0+,B0,1,0,8
