        .def _answer, _asm_double
        .ref _exercise, _float_zero, _double_zero
        .text
_answer:
        MOVE A9,-*SP,1
        MOVE A14,-*SP,1
        MOVI 80000h,A14,L
        MOVK 17,A9

; A result slot is required even when there are no declared arguments.
        ADDK 32,A14
        MOVE A14,-*SP,1
        CALLA _float_zero
        MOVE -*A14,A8,1
        CMPI 80000000h,A8
        JRNE FAIL

        ADDI 64,A14,W
        MOVE A14,-*SP,1
        CALLA _double_zero
        MOVE -*A14,A8,1
        CMPI 0C0020000h,A8
        JRNE FAIL
        MOVE -*A14,A8,1
        CMPI 0,A8,W
        JRNE FAIL
        CMPI 17,A9,W
        JRNE FAIL

        CALLA _exercise
        CMPI 80000h,A14
        JRNE FAIL
        JRUC RESTORE
FAIL:
        MOVI 0,A8,W
RESTORE:
        MOVE *SP+,A14,1
        MOVE *SP+,A9,1
        RETS 0

_asm_double:
; At entry the last argument occupies two low-to-high words.
        MOVE *A14(-32),A8,1
        CMPI 03FC00000h,A8
        JRNE BAD
        MOVE *A14(-96),A8,1
        CMPI 0,A8,W
        JRNE BAD
        MOVE *A14(-64),A8,1
        CMPI 040020000h,A8
        JRNE BAD
        MOVI 0C0020000h,A8
        JRUC RESULT
BAD:
        MOVI 0,A8,W
RESULT:
        MOVE *SP(32),A14,1
        MOVE A8,*A14(-32),1
        MOVI 0,A8,W
        MOVE A8,*A14(-64),1
        RETS 2
        .end
