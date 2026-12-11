; Part of the LLVM Project, under the Apache License v2.0 with LLVM Exceptions.
; SPDX-License-Identifier: Apache-2.0 WITH LLVM-exception

        .def ___tms34082_adddf3
        .ref ___adddf3
        .text
        .coproc 0
___tms34082_adddf3:
        MMTM SP,A0,A1,A2,A3,A4
        MOVE *A14(-64),A0,1
        MOVE *A14(-32),A1,1
        MOVE *A14(-128),A2,1
        MOVE *A14(-96),A3,1

; Classify the high words. Two same-sign normals below exponent 2046
; cannot underflow or overflow.
        MOVE A1,A4
        XOR A3,A4
        ANDI 80000000h,A4
        JRNE SOFT
        MOVE A1,A4
        ANDI 7FF00000h,A4
        JREQ SOFT
        CMPI 7FE00000h,A4,L
        JRGE SOFT
        MOVE A3,A4
        ANDI 7FF00000h,A4
        JREQ SOFT
        CMPI 7FE00000h,A4,L
        JRGE SOFT

; CONFIG.LOAD selects the low-word-first stack and register order.
        MOVD A0,A1,RA0
        MOVD A2,A3,RB0
        ADDD RA0,RB0,RA1
        MOVD RA1,A0,A1
        MOVE *SP(192),A14,1
        MOVE A0,*A14(-64),1
        MOVE A1,*A14(-32),1
        MMFM SP,A0,A1,A2,A3,A4
        RETS 2
SOFT:
        MMFM SP,A0,A1,A2,A3,A4
        JAUC ___adddf3
        .end
