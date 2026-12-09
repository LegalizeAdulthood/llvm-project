        .def _c_int00, DONE, RESULT
        .ref _answer, _counter, cinit
        .text
_c_int00:
        MOVI 3800h,A14,W
        MOVI 4000h,SP,W
        MOVI 3700h,A13,W
        SETF 16,0,0
        SETF 32,0,1

; Make the zero-initialization check independent of the simulator's RAM fill.
        MOVK 31,A0
        MOVE A0,@_counter,1
        MOVI 0,A0,W
        MOVE A0,@_counter,1

; TI's ROM-model linker supplies cinit and terminates its table.
        MOVE @INIT_PTR,A0,1
        CMPI -1,A0,W
        JREQ CALL_C
NEXT:
        MOVE *A0+,A1,0
        CMPI 0,A1,W
        JREQ CALL_C
        MOVE *A0+,A2,1
COPY:
        MOVE *A0+,*A2+,0
        DSJ A1,COPY
        JRUC NEXT
CALL_C:
        CALLA _answer
        MOVE A8,@RESULT,1
DONE:
        JRUC DONE

        .data
RESULT:
        .long 0
INIT_PTR:
        .long cinit
        .end
