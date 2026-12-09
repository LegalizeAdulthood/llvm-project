; RUN: llvm-mc -triple=tms340 -mcpu=tms34010 -verify < %s
; RUN: llvm-mc -triple=tms340 -mcpu=tms34020 -verify < %s

; expected-error@+1 {{unknown jump condition}}
        JRX $
; expected-error@+1 {{branch target must be aligned to 16 bits}}
        JRUC $+1
; expected-error@+1 {{relative jump displacement does not fit signed 16 bits}}
        JRUC $+524320, L
; expected-error@+1 {{relative jump displacement does not fit signed 16 bits}}
        JREQ $-524272, L
; expected-error@+1 {{expected 'L' to select the long jump}}
        JREQ $+32, S
