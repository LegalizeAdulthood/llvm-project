; Part of the LLVM Project, under the Apache License v2.0 with LLVM Exceptions.
; See https://llvm.org/LICENSE.txt for license information.
; SPDX-License-Identifier: Apache-2.0 WITH LLVM-exception

        .def ___muldi3
        .text
___muldi3:
        MMTM SP,A0,A1,A2,A3
        MOVE *A14(-64),A0,1
        MOVE *A14(-32),A1,1
        MOVE *A14(-128),A2,1
        MOVE *A14(-96),A3,1

; The even destination receives the high word, then the following odd
; register receives the low word. Only cross-product low words matter.
        MOVE A0,A8
        MPYU A2,A8
        MPYU A2,A1
        MPYU A0,A3
        ADD A1,A8
        ADD A3,A8

; The calling convention returns the low word in A8.
        MOVE A8,A0
        MOVE A9,A8
        MOVE A0,A9
        MOVE *SP(160),A14,1
        MMFM SP,A0,A1,A2,A3
        RETS 2
        .end
