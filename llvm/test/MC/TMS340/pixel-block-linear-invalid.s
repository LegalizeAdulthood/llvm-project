; RUN: llvm-mc -triple=tms340 -mcpu=tms34010 -verify < %s
; RUN: llvm-mc -triple=tms340 -mcpu=tms34020 -verify < %s

; expected-error@+1 {{expected a graphics address mode}}
        PIXBLT
; expected-error@+1 {{invalid PIXBLT source mode}}
        PIXBLT A0,L
; expected-error@+1 {{expected comma}}
        PIXBLT L
; expected-error@+1 {{expected a graphics address mode}}
        PIXBLT L,
; expected-error@+1 {{invalid PIXBLT destination mode}}
        PIXBLT L,B
; expected-error@+1 {{expected newline}}
        PIXBLT L,L,L
