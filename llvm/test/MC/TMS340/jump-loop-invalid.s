; RUN: llvm-mc -triple=tms340 -mcpu=tms34010 -verify < %s
; RUN: llvm-mc -triple=tms340 -mcpu=tms34020 -verify < %s

; expected-error@+1 {{DSJS displacement must be between -31 and 31 words}}
        DSJS A1, $+528
; expected-error@+1 {{DSJS displacement must be between -31 and 31 words}}
        DSJS B1, $-496
; expected-error@+1 {{relative jump displacement does not fit signed 16 bits}}
        DSJ A1, $+524320
; expected-error@+1 {{branch target must be aligned to 16 bits}}
        DSJEQ A1, $-1
; expected-error@+1 {{expected TMS340 register}}
        DSJNE B16, $
; expected-error@+1 {{expected 'B' for the backward zero displacement}}
        DSJS A2, $, B
