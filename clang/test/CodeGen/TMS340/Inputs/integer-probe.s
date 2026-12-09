        .def _answer
        .ref _exercise, ___udivmoddi4
        .text
_answer:
; Give nested compiler-rt calls their own program-stack region.
        MOVE A14,-*SP,1
        MOVI 40000h,A14,L
; Divide 2^32 by 3. The remainder pointer is the last declared argument.
        MOVE A14,-*SP,1
        MOVI REMAINDER,A8
        MOVE A8,*A14+,1
        MOVK 3,A8
        MOVE A8,*A14+,1
        MOVI 0,A8,W
        MOVE A8,*A14+,1
        MOVE A8,*A14+,1
        MOVK 1,A8
        MOVE A8,*A14+,1
        CALLA ___udivmoddi4
        CMPI 40000h,A14
        JRNE FAIL
        CMPI 055555555h,A8
        JRNE FAIL
        CMPI 0,A9,W
        JRNE FAIL
        MOVE @REMAINDER,A8,1
        CMPI 1,A8,W
        JRNE FAIL
        MOVE @REMAINDER+32,A8,1
        CMPI 0,A8,W
        JRNE FAIL
        CALLA _exercise
        CMPI 40000h,A14
        JRNE FAIL
        JRUC RESTORE
FAIL:
        MOVI 0,A8,W
RESTORE:
        MOVE *SP+,A14,1
        RETS 0

        .data
REMAINDER:
        .long -1,-1
        .end
