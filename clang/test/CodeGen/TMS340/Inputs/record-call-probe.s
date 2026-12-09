        .def _answer, _asm_pair
        .ref _exercise, _update_pair, _update_packed
        .text
_answer:
; Call C with a two-word record and a separate scalar. The result slot
; address is nearest the incoming A14.
        MOVE A14,-*SP,1
        MOVK 5,A8
        MOVE A8,*A14+,1
        MOVK 11,A8
        MOVE A8,*A14+,1
        MOVK 22,A8
        MOVE A8,*A14+,1
        MOVI PAIRRESULT,A8
        MOVE A8,*A14+,1
        CALLA _update_pair
        MOVE @PAIRRESULT,A8,1
        CMPI 16,A8,W
        JRNE FAIL
        MOVE @PAIRRESULT+32,A8,1
        CMPI 17,A8,W
        JRNE FAIL

; A zero destination discards the result without writing address zero.
        MOVK 9,A8
        MOVE A8,@0,1
        MOVE A14,-*SP,1
        MOVK 5,A8
        MOVE A8,*A14+,1
        MOVK 11,A8
        MOVE A8,*A14+,1
        MOVK 22,A8
        MOVE A8,*A14+,1
        MOVI 0,A8,W
        MOVE A8,*A14+,1
        CALLA _update_pair
        MOVE @0,A8,1
        CMPI 9,A8,W
        JRNE FAIL

; Pass a seven-byte record in two slots. Check the byte following the
; result to catch a copy of the rounded slot instead of the payload.
        MOVE A14,-*SP,1
        MOVK 19,A8
        MOVE A8,*A14+,1
        MOVI 0AA04001Eh,A8
        MOVE A8,*A14+,1
        MOVI PACKRESULT,A8
        MOVE A8,*A14+,1
        CALLA _update_packed
        MOVE @PACKRESULT,A8,1
        CMPI 20,A8,W
        JRNE FAIL
        MOVE @PACKRESULT+32,A8,1
        CMPI 05A070024h,A8
        JRNE FAIL

        CALLA _exercise
        RETS 0
FAIL:
        MOVI 0,A8,W
        RETS 0

_asm_pair:
        MOVE A0,-*SP,1
        MOVE *A14(-32),A0,1
        MOVE *A14(-64),A8,1
        CMPI 7,A8,W
        JRNE BAD
        MOVE *A14(-128),A8,1
        CMPI 11,A8,W
        JRNE BAD
        MOVE *A14(-96),A8,1
        CMPI 22,A8,W
        JRNE BAD
        MOVE *A14(-160),A8,1
        CMPI 3,A8,W
        JRNE BAD
        MOVK 21,A8
        MOVE A8,*A0+,1
        MOVK 32,A8
        MOVE A8,*A0,1
        JRUC RETURN
BAD:
        MOVI 0,A8,W
        MOVE A8,*A0+,1
        MOVE A8,*A0,1
RETURN:
        MOVE *SP(64),A14,1
        MOVE *SP+,A0,1
        RETS 2

        .data
PAIRRESULT:
        .long 0,0
PACKRESULT:
        .long 0,05A000000h
        .end
