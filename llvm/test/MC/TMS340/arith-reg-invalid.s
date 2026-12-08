; RUN: llvm-mc -triple=tms340 -mcpu=tms34010 -verify < %s
; RUN: llvm-mc -triple=tms340 -mcpu=tms34020 -verify < %s

; expected-error@+1 {{register operands must be in the same file}}
        ADD A0, B0
; expected-error@+1 {{register operands must be in the same file}}
        ADDC B14, A0
; expected-error@+1 {{register operands must be in the same file}}
        SUB A15, B0
; expected-error@+1 {{register operands must be in the same file}}
        SUBB A14, B15
; expected-error@+1 {{register operands must be in the same file}}
        CMP B0, A14
; expected-error@+1 {{expected TMS340 register}}
        ADD A16, A0
; expected-error@+1 {{expected TMS340 register}}
        CMP B0, B16
