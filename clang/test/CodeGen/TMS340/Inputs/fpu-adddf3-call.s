        .def _asm_add_f64
        .ref _add_f64
        .text
_asm_add_f64:
        MMTM SP,A0,A1,A2,A3
        MOVE *A14(-64),A0,1
        MOVE *A14(-32),A1,1
        MOVE *A14(-128),A2,1
        MOVE *A14(-96),A3,1

; The assembly caller reserves the C result slot and saves STK before
; pushing the right operand and then the left operand, each low first.
        ADDI 64,A14,W
        MOVE A14,-*SP,1
        MOVE A2,*A14+,1
        MOVE A3,*A14+,1
        MOVE A0,*A14+,1
        MOVE A1,*A14+,1
        CALLA _add_f64
        MOVE -*A14,A1,1
        MOVE -*A14,A0,1
        MOVE *SP(160),A14,1
        MOVE A0,*A14(-64),1
        MOVE A1,*A14(-32),1
        MMFM SP,A0,A1,A2,A3
        RETS 2
        .end
