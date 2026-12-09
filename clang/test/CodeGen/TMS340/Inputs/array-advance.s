        .def _advance
        .text
_advance:
        MOVE *A14(-32),A8,1
        ADDK 8,A8
        MOVE *SP(32),A14,1
        RETS 2
        .end
