        .def _gfxprobe
        .ref _draw,_gfxirq
        .sect ".trap"
        .long _gfxirq
        .text
_gfxprobe:
        ; Leave room for nested C frames and the full interrupt context.
        MOVE A12,-*SP,1
        MOVE SP,A12
        MOVI 5000h,SP,W
        MMTM B15,B3,B4,B9
        MOVI 13579BDFh,B3,L
        MOVI 2468ACE0h,B4,L
        MOVI 76543210h,B9,L
        CALLA _draw
        CMPI 13579BDFh,B3,L
        JRNE BADGFX
        CMPI 2468ACE0h,B4,L
        JRNE BADGFX
        CMPI 76543210h,B9,L
        JRNE BADGFX
        JRUC GFXRET
BADGFX:
        MOVI 0,A8,W
GFXRET:
        MMFM B15,B3,B4,B9
        MOVE A12,SP
        MOVE *SP+,A12,1
        RETS 0
        .end
