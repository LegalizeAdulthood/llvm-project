; Part of the LLVM Project, under the Apache License v2.0 with LLVM Exceptions.
; SPDX-License-Identifier: Apache-2.0 WITH LLVM-exception

        .def ___tms34082_addsf3
        .ref ___addsf3
        .text
        .coproc 0
___tms34082_addsf3:
        MMTM SP,A0,A1,A2
        MOVE *A14(-64),A0,1
        MOVE *A14(-32),A1,1

; Same-sign normals with exponents below 254 cannot underflow or overflow.
        MOVE A0,A2
        XOR A1,A2
        ANDI 80000000h,A2
        JRNE SOFT
        MOVE A0,A2
        ANDI 7F800000h,A2
        JREQ SOFT
        CMPI 7F000000h,A2,L
        JRGE SOFT
        MOVE A1,A2
        ANDI 7F800000h,A2
        JREQ SOFT
        CMPI 7F000000h,A2,L
        JRGE SOFT

        ADDF A0,A1,RA0,RB0,RA1
        MOVF RA1,A0
        MOVE *SP(128),A14,1
        MOVE A0,*A14(-32),1
        MMFM SP,A0,A1,A2
        RETS 2
SOFT:
        MMFM SP,A0,A1,A2
        JAUC ___addsf3
        .end
