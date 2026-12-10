; Part of the LLVM Project, under the Apache License v2.0 with LLVM Exceptions.
; See https:;llvm.org/LICENSE.txt for license information.
; SPDX-License-Identifier: Apache-2.0 WITH LLVM-exception

        .sect ".pinit"
        .even
        .ifdef TMS340_CRT_END
        .def _tms340_pinit_end
_tms340_pinit_end:
        .long 0
        .else
        .def _tms340_pinit_begin
        .long 0
_tms340_pinit_begin:
        .endif
        .end
