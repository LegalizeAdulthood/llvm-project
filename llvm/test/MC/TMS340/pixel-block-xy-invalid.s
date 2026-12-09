; RUN: llvm-mc -triple=tms340 -mcpu=tms34010 -verify < %s
; RUN: llvm-mc -triple=tms340 -mcpu=tms34020 -verify < %s

; expected-error@+1 {{expected comma}}
        PIXBLT XY B
; expected-error@+1 {{invalid PIXBLT destination mode}}
        PIXBLT XY,B
; expected-error@+1 {{expected newline}}
        PIXBLT XY,XY,XY
