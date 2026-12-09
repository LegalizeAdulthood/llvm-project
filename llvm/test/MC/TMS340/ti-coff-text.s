; RUN: llvm-mc -triple=tms340 -mcpu=tms34010 -mattr=+ti-coff -filetype=obj %s -o %t.10.obj
; RUN: llvm-mc -triple=tms340 -mcpu=tms34020 -mattr=+ti-coff -filetype=obj %s -o %t.20.obj
; RUN: %python -c "import sys; print(open(sys.argv[1], 'rb').read().hex())" %t.10.obj | FileCheck %s
; RUN: %python -c "import sys; print(open(sys.argv[1], 'rb').read().hex())" %t.20.obj | FileCheck %s

; Appendix A.2 and A.4. One 16-bit .text word starts at file offset 0x3c.
; CHECK: 90000100000000000000000000000000000044002e746578740000000000000000000000100000003c000000000000000000000000000000200000000003{{$}}

        NOP
