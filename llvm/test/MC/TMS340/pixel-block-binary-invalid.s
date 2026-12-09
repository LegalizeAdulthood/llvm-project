; RUN: llvm-mc -triple=tms340 -mcpu=tms34010 -verify < %s
; RUN: llvm-mc -triple=tms340 -mcpu=tms34020 -verify < %s

; expected-error@+1 {{expected comma}}
        PIXBLT B B
; expected-error@+1 {{invalid PIXBLT destination mode}}
        PIXBLT B,B
; expected-error@+1 {{expected newline}}
        PIXBLT B,L,XY
