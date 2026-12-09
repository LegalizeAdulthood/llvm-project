        .def START, DONE, RESULT
        .ref _answer
        .text
START:
        MOVI 3800h,A14,W
        MOVI 4000h,SP,W
        MOVI 3700h,A13,W
        SETF 32,0,1
        CALLA _answer
        MOVE A8,@RESULT,1
DONE:
        JRUC DONE

        .data
RESULT:
        .long 0
        .end
