; RUN: llvm-mc -triple=tms340 -mcpu=tms34020 -verify < %s

; expected-error@+1 {{expected newline}}
        VLCOL B9
; expected-error@+1 {{expected a graphics address mode}}
        VFILL
; expected-error@+1 {{VRAM write requires L as the destination mode}}
        VFILL XY
; expected-error@+1 {{VBLT requires B as the source mode}}
        VBLT L,L
; expected-error@+1 {{expected comma}}
        VBLT B L
; expected-error@+1 {{VRAM write requires L as the destination mode}}
        VBLT B,XY
; expected-error@+1 {{expected newline}}
        VBLT B,L,L
