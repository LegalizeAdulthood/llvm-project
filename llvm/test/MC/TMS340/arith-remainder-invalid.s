; RUN: llvm-mc -triple=tms340 -mcpu=tms34010 -verify %s
; RUN: llvm-mc -triple=tms340 -mcpu=tms34020 -verify %s

; expected-error@+1 {{register operands must be in the same file}}
        MODS A1, B2
; expected-error@+1 {{register operands must be in the same file}}
        MODU B1, A3
; expected-error@+1 {{expected TMS340 register}}
        MODS A16, A2
; expected-error@+1 {{expected TMS340 register}}
        MODU B1, B16
; expected-error@+1 {{expected TMS340 register}}
        MODU 2, B1
; expected-error@+1 {{expected newline}}
        MODS A1, A14, A15
