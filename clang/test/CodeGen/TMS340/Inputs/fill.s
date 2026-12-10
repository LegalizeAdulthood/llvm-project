        .ifdef DEBUG
        .file "fill.s"
        .endif
        .def _fill
        .text
; TI C ABI: dst, ink, and count occupy three 32-bit argument slots.
; Return ink in A8. The cursor in A0 advances by one four-bit pixel.
        .ifdef DEBUG
        .sym _fill,_fill,46,2
        .endif
_fill:
        .ifdef DEBUG
        .func 11
        .sym dst,-32,30,9,32
        .sym ink,-64,14,9,32
        .sym count,-96,14,9,32
        .sym cursor,0,30,4,32
        .endif
        MMTM SP,A0,A1,A13
        MOVE A14,A13
        MOVE *A13(-32),A0,1
        MOVE *A13(-64),A8,1
        MOVE *A13(-96),A1,1
        CMPI 0,A1,W
        JREQ return
loop:
        .ifdef DEBUG
        .line 20
        .endif
        PIXT A8,*A0
        ADDK 4,A0
        DSJ A1,loop
return:
        .ifdef DEBUG
        .line 27
        .endif
        MOVE *SP(128),A14,1
        MMFM SP,A0,A1,A13
        RETS 2
        .ifdef DEBUG
; Mask bits 0, 1, 13 describe the saves. Bit 14 describes incoming A14.
        .endfunc 39,06003h,0
        .endif
        .end
