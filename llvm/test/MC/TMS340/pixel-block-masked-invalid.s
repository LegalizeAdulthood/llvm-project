; RUN: llvm-mc -triple=tms340 -mcpu=tms34020 -verify < %s

; expected-error@+1 {{masked PIXBLT requires a linear source}}
        PIXBLT B,M,L
; expected-error@+1 {{masked PIXBLT requires a linear source}}
        PIXBLT XY,M,L
; expected-error@+1 {{masked PIXBLT requires a linear destination}}
        PIXBLT L,M,XY
; expected-error@+1 {{expected comma}}
        PIXBLT L,M
; expected-error@+1 {{expected newline}}
        PIXBLT L,M,L,L
