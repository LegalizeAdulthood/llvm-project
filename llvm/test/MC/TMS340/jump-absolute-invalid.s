; RUN: llvm-mc -triple=tms340 -mcpu=tms34010 -verify < %s
; RUN: llvm-mc -triple=tms340 -mcpu=tms34020 -verify < %s

; expected-error@+1 {{unknown jump condition}}
        JAX 0
; expected-error@+1 {{bit address does not fit in unsigned 32 bits}}
        JAUC -1
; expected-error@+1 {{bit address does not fit in unsigned 32 bits}}
        JAEQ 4294967296
; expected-error@+1 {{expected newline}}
        JANE 0, 1
