        .def START,DONE,RESULT
        .ref .bss,end,cinit
        .ref _tms340_cxx_init,_tms340_cxx_fini,_answer,_destroyed
        .text
START:
        MOVI 3800h,A14,W
        MOVI 4000h,SP,W
        MOVI 3700h,A13,W
        SETF 16,0,0
        SETF 32,0,1

; Zero the linked BSS in words, including the C++ runtime registry.
        MOVI .bss,A0
        MOVI end,A1
        MOVI 0,A2,W
ZERO:
        CMP A1,A0
        JREQ CINIT
        MOVE A2,*A0+,0
        JRUC ZERO

; Apply the TI ROM-model initializers before calling any C++ code.
CINIT:
        MOVE @INIT_PTR,A0,1
        CMPI -1,A0,W
        JREQ RUN_CXX
NEXT:
        MOVE *A0+,A1,0
        CMPI 0,A1,W
        JREQ RUN_CXX
        MOVE *A0+,A2,1
COPY:
        MOVE *A0+,*A2+,0
        DSJ A1,COPY
        JRUC NEXT

RUN_CXX:
        CALLA _tms340_cxx_init
        CALLA _answer
        MOVE A8,@RESULT,1
        CALLA _tms340_cxx_fini
        CALLA _tms340_cxx_fini
        MOVE @_destroyed,A0,1
        CMPI 4532,A0,W
        JRNE BAD
        MOVE @RESULT,A8,1
        JRUC DONE
BAD:
        MOVI 0,A8,W
        MOVE A8,@RESULT,1
DONE:
        JRUC DONE

        .data
RESULT: .long 0
INIT_PTR: .long cinit
        .end
