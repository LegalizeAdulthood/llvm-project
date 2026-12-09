        .def _answer
        .ref _exercise
        .text
_answer:
        MOVE A14,-*SP,1
        MOVI 80000h,A14,L
        CALLA _exercise
        CMPI 80000h,A14
        JREQ RESTORE
        MOVI 0,A8,W
RESTORE:
        MOVE *SP+,A14,1
        RETS 0
        .end
