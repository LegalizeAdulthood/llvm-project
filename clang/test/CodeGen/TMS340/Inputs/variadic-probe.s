        .def _answer, _inspect_cursor
        .ref _checksum, _exercise, _bytes
        .text
_answer:
; Push five anonymous arguments, then both named arguments.
        MOVE A14,-*SP,1
        MOVK 1,A8
        MOVE A8,*A14+,1
        MOVI 0ABCD1234h,A8
        MOVE A8,*A14+,1
        MOVI _bytes+8,A8
        MOVE A8,*A14+,1
        MOVI 65530,A8
        MOVE A8,*A14+,1
        MOVI -7,A8,W
        MOVE A8,*A14+,1
        MOVK 9,A8
        MOVE A8,*A14+,1
        MOVK 5,A8
        MOVE A8,*A14+,1
        CALLA _checksum
        CMPI 65603,A8
        JRNE FAIL
        CALLA _exercise
        RETS 0
FAIL:
        MOVI 0,A8,W
        RETS 0

; A C va_list value is the native address of the most recently read
; slot, or the last named argument immediately after va_start.
_inspect_cursor:
        MOVE *A14(-32),A8,1
        MOVE *A8,A8,1
        MOVE *SP(32),A14,1
        RETS 2
        .end
