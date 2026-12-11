        .def _block_probe
        .ref _draw_block
        .text
_block_probe:
        MMTM B15,B0,B1,B2,B3,B4,B5,B6,B7,B8,B9,B10,B11,B12,B13,B14
        MOVI 10,B0,W
        MOVI 11,B1,W
        MOVI 12,B2,W
        MOVI 13,B3,W
        MOVI 17,B7,W
        MOVI 19,B9,W
        MOVI 20,B10,W
        MOVI 24,B14,W
        MOVI 14,B4,W
        MOVI 15,B5,W
        MOVI 16,B6,W
        MOVI 18,B8,W
        MOVI 21,B11,W
        MOVI 22,B12,W
        MOVI 23,B13,W
        CALLA _draw_block
        CMPI 14,B4,W
        JRNE BADBLOCK
        CMPI 15,B5,W
        JRNE BADBLOCK
        CMPI 16,B6,W
        JRNE BADBLOCK
        CMPI 18,B8,W
        JRNE BADBLOCK
        CMPI 21,B11,W
        JRNE BADBLOCK
        CMPI 22,B12,W
        JRNE BADBLOCK
        CMPI 23,B13,W
        JRNE BADBLOCK
        CMPI 10,B0,W
        JRNE BADBLOCK
        CMPI 11,B1,W
        JRNE BADBLOCK
        CMPI 12,B2,W
        JRNE BADBLOCK
        CMPI 13,B3,W
        JRNE BADBLOCK
        CMPI 17,B7,W
        JRNE BADBLOCK
        CMPI 19,B9,W
        JRNE BADBLOCK
        CMPI 20,B10,W
        JRNE BADBLOCK
        CMPI 24,B14,W
        JREQ BLOCKRET
BADBLOCK:
        MOVI 0,A8,W
BLOCKRET:
        MMFM B15,B0,B1,B2,B3,B4,B5,B6,B7,B8,B9,B10,B11,B12,B13,B14
        RETS 0
        .end
