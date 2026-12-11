; Part of the LLVM Project, under the Apache License v2.0 with LLVM Exceptions.
; SPDX-License-Identifier: Apache-2.0 WITH LLVM-exception

        .def ___tms34082_subdf3, ___tms34082_muldf3, ___tms34082_divdf3
        .ref ___subdf3, ___muldf3, ___divdf3
        .text
        .coproc 0

___tms34082_subdf3:
        MMTM SP,A0,A1,A2,A3,A4,A5
        MOVK 1,A5
        JRUC CLASSIFY
___tms34082_muldf3:
        MMTM SP,A0,A1,A2,A3,A4,A5
        MOVK 2,A5
        JRUC CLASSIFY
___tms34082_divdf3:
        MMTM SP,A0,A1,A2,A3,A4,A5
        MOVK 3,A5

CLASSIFY:
        MOVE *A14(-64),A0,1
        MOVE *A14(-32),A1,1
        MOVE *A14(-128),A2,1
        MOVE *A14(-96),A3,1

; Unbiased exponents from -250 through 250 keep nonzero results normal.
        MOVE A1,A4
        ANDI 7FF00000h,A4
        CMPI 30500000h,A4,L
        JRLT SOFT
        CMPI 4F900000h,A4,L
        JRGT SOFT
        MOVE A3,A4
        ANDI 7FF00000h,A4
        CMPI 30500000h,A4,L
        JRLT SOFT
        CMPI 4F900000h,A4,L
        JRGT SOFT

; Use software for exact cancellation to preserve the sign of zero.
        CMPK 1,A5
        JRNE EXECUTE
        CMP A3,A1
        JRNE EXECUTE
        CMP A2,A0
        JREQ SOFT

EXECUTE:
        MOVD A0,A1,RA0
        MOVD A2,A3,RB0
        CMPK 1,A5
        JREQ SUBTRACT
        CMPK 2,A5
        JREQ MULTIPLY
        DIVD RA0,RB0,RA1
        JRUC RESULT
SUBTRACT:
        SUBD RA0,RB0,RA1
        JRUC RESULT
MULTIPLY:
        MPYD RA0,RB0,RA1
RESULT:
        MOVD RA1,A0,A1
        MOVE *SP(224),A14,1
        MOVE A0,*A14(-64),1
        MOVE A1,*A14(-32),1
        MMFM SP,A0,A1,A2,A3,A4,A5
        RETS 2

SOFT:
        CMPK 1,A5
        JREQ SOFT_SUB
        CMPK 2,A5
        JREQ SOFT_MUL
        MMFM SP,A0,A1,A2,A3,A4,A5
        JAUC ___divdf3
SOFT_SUB:
        MMFM SP,A0,A1,A2,A3,A4,A5
        JAUC ___subdf3
SOFT_MUL:
        MMFM SP,A0,A1,A2,A3,A4,A5
        JAUC ___muldf3
        .end
