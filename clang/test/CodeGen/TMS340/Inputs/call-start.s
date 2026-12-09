        .def START, DONE, RESULT, TOASM, ORDER, TWICE, _asm_check
        .ref _answer, _call_asm, _call_twice, _first
        .text
START:
        MOVI 3800h,A14,W
        MOVI 4000h,SP,W
        MOVI 3700h,A13,W
        SETF 32,0,1
        MOVK 8,A0
        MOVK 9,A1
        MOVK 10,A2
        MOVK 11,A7
        MOVK 12,A9
        MOVK 13,B0
        MOVK 14,B7
        MOVK 15,B14

        CALLA _answer
        MOVE A8,@RESULT,1
        CALLA _call_asm
        MOVE A8,@TOASM,1
        CALLA _call_twice
        MOVE A8,@TWICE,1

; The compiled callee returns only its first argument.
        MOVE A14,-*SP,1
        MOVK 17,A8
        MOVE A8,*A14+,1
        MOVI 42,A8,W
        MOVE A8,*A14+,1
        CALLA _first
        MOVE A8,@ORDER,1
DONE:
        JRUC DONE

; Check the caller's signed and unsigned 32-bit argument slots.
_asm_check:
        MOVE *A14(-32),A8,1
        CMPI -2,A8,W
        JRNE BAD
        MOVE *A14(-64),A8,1
        CMPI 65520,A8
        JRNE BAD
        MOVI 42,A8,W
RESTORE:
        MOVE *SP(32),A14,1
        RETS 2
BAD:
        MOVK 1,A8
        JRUC RESTORE

        .data
RESULT: .long 0
TOASM:  .long 0
TWICE:  .long 0
ORDER:  .long 0
        .end
