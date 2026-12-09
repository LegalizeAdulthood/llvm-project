        .def _answer, _many_args, _no_args
        .ref _exercise
        .text
_answer:
        MMTM SP,A0,A3,A7,A9,A12
        MOVE A14,-*SP,1
        MOVI 10000h,A14,L
        MOVE SP,@SAVEDSP,1
        MOVK 5,A0
        MOVK 9,A3
        MOVK 13,A7
        MOVK 15,A9
        MOVK 18,A12
        MOVE A14,-*SP,1
        MOVI 65534,A8
        MOVE A8,*A14+,1
        MOVI -3,A8,W
        MOVE A8,*A14+,1
        CALLA _exercise
        CMPI 42,A8,W
        JRNE FAIL
        CMPI 10000h,A14,L
        JRNE FAIL
        MOVE @SAVEDSP,A8,1
        CMP SP,A8
        JRNE FAIL
        CMPI 3700h,A13,W
        JRNE FAIL
        CMPI 5,A0,W
        JRNE FAIL
        CMPI 9,A3,W
        JRNE FAIL
        CMPI 13,A7,W
        JRNE FAIL
        CMPI 15,A9,W
        JRNE FAIL
        CMPI 18,A12,W
        JRNE FAIL
        GETST A8
        ANDI 0FC0h,A8
        JRNE FAIL
        MOVI 42,A8,W
        JRUC EXIT
FAIL:
        MOVI 0,A8,W
EXIT:
        MOVE *SP+,A14,1
        MMFM SP,A0,A3,A7,A9,A12
        RETS 0

_many_args:
        MOVE *A14(-32),A8,1
        CMPI -2,A8,W
        JRNE BAD_ARGS
        MOVE *A14(-64),A8,1
        CMPI 65520,A8
        JRNE BAD_ARGS
        MOVE *A14(-96),A8,1
        CMPI 1,A8,W
        JRNE BAD_ARGS
        MOVE *A14(-352),A8,1
        CMPI 9,A8,W
        JRNE BAD_ARGS
        MOVE *A14(-704),A8,1
        CMPI 20,A8,W
        JRNE BAD_ARGS
        GETST A8
        ANDI 0FC0h,A8
        JRNE BAD_ARGS
        SETF 7,1,0
        MOVK 2,A8
        JRUC RETURN_ARGS
BAD_ARGS:
        MOVI -100,A8,W
RETURN_ARGS:
        MOVE *SP(32),A14,1
        RETS 2

_no_args:
        MOVK 7,A8
        RETS 0

        .data
SAVEDSP: .long 0
        .end
