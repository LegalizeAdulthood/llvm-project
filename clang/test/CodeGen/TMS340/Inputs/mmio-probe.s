        .def _marker, _verify_addresses
        .text
_marker:
        RETS 0
_verify_addresses:
        MOVE *A14(-32),A8,1
        CMPI _marker,A8,L
        JRNE BAD
        MOVE *A14(-64),A8,1
        CMPI 0C0000150h,A8,L
        JRNE BAD
        SETF 16,0,0
        MOVE @0C0000150h,A8,0
        CMPI 8,A8,W
        JRNE BAD
        MOVK 1,A8
        JRUC DONE
BAD:
        MOVI 0,A8,W
DONE:
        MOVE *SP(32),A14,1
        RETS 2
        .end
