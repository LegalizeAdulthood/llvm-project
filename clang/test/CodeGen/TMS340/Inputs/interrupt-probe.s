        .def _irqtest
        .ref _irq
        .sect ".trap"
        .long _irq
        .text
_irqtest:
        PUSHST
        MMTM SP,A0,A1,A9
        MMTM B15,B0,B14
        MOVI 12345678h,A8,L
        MOVI 23456789h,A9,L
        MOVI 3456789Ah,B0,L
        MOVI 456789ABh,B14,L
        ; Interrupt between changing a field and restoring the C setting.
        SETF 7,1,1
        SETF 11,1,0
        SETC
        GETST A0
        TRAP 1
        GETST A1
        CMP A0,A1
        JRNE FAIL
        CMPI 12345678h,A8,L
        JRNE FAIL
        CMPI 23456789h,A9,L
        JRNE FAIL
        CMPI 3456789Ah,B0,L
        JRNE FAIL
        CMPI 456789ABh,B14,L
        JRNE FAIL
        MOVK 1,A8
        JRUC DONEIRQ
FAIL:
        MOVI 0,A8,W
DONEIRQ:
        MMFM B15,B0,B14
        MMFM SP,A0,A1,A9
        POPST
        RETS 0
        .end
