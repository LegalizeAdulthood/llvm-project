; RUN: split-file %s %t
; RUN: llvm-mc -triple=tms340 -mcpu=tms34010 -filetype=obj %t/caller.s -o %t/caller10.obj
; RUN: llvm-mc -triple=tms340 -mcpu=tms34020 -filetype=obj %t/caller.s -o %t/caller20.obj
; RUN: llvm-mc -triple=tms340 -mcpu=tms34010 -filetype=obj %t/callee.s -o %t/callee10.obj
; RUN: llvm-mc -triple=tms340 -mcpu=tms34020 -filetype=obj %t/callee.s -o %t/callee20.obj
; RUN: %python %S/Inputs/print-ti-coff.py %t/caller10.obj | FileCheck %s
; RUN: %python %S/Inputs/print-ti-coff.py %t/caller20.obj | FileCheck %s

; Two packed records of 37 bits use 74 bits, then 6 bits of padding.
; The second record has fields (-37, 5, 341, -123).
; CHECK: .data paddr=0 vaddr=0 bits=208
; CHECK-NEXT: data 0100000060bb5515fe0300000000000000000000000025000000
; CHECK-DAG: _combine value=0 section=0 type=0 storage=2
; CHECK-DAG: _leaf value=0 section=0 type=0 storage=2
; CHECK-DAG: _records value=0 section=2 type=0 storage=2
; CHECK-DAG: _result value=80 section=2 type=0 storage=2
; CHECK-DAG: _leaf_result value=112 section=2 type=0 storage=2

;--- caller.s
        .def START, DONE, _records, _result, _leaf_result
        .ref _combine, _leaf
        .text
START:
        MOVI 3800h,A14
        MOVI 4000h,SP
        MOVI 3700h,A13
        MOVI 76543210h,A7
        SETF 32,0,1

; The prototype is int combine(signed char delta, struct Record *record).
; The second packed array element is 37 bits from the base.
        MOVE A14,-*SP,1
        MOVE @record_pointer,A1,1
        MOVE A1,*A14+,1
        MOVI -2,A2,W
        MOVE A2,*A14+,1
        CALLA _combine
        MOVE A8,@_result,1

; Call a zero-argument function via a relocated function pointer.
        MOVE @leaf_pointer,A3,1
        CALL A3
        MOVE A8,@_leaf_result,1
DONE:
        JRUC DONE

        .data
_records:
        .field 1,8
        .field 0,3
        .field 0,10
        .field 0,16
        .field -37,8
        .field 5,3
        .field 341,10
        .field -123,16
        .field 0,6
_result:
        .long 0
_leaf_result:
        .long 0
leaf_pointer:
        .long _leaf
record_pointer:
        .long _records+37
        .end

;--- callee.s
        .def _combine, _leaf
        .text
_combine:
        MMTM SP,A0,A1,A2,A7,A13
        MOVE A14,A13
        ADDI 32,A14
        MOVE *A13(-32),A0,1
        MOVE *A13(-64),A1,1

; Decode the record using its field widths and signedness. Field 1 stays
; available for the two stacks while field 0 is used to read each member.
        SETF 8,1,0
        MOVE *A1+,A2,0
        MOVE A2,A7
        NEG A7
        SETF 3,0,0
        MOVE *A1+,A2,0
        ADD A2,A7
        SETF 10,0,0
        MOVE *A1+,A2,0
        ADD A2,A7
        SETF 16,1,0
        MOVE *A1,A2,0
        ADD A2,A7
        SUB A0,A7

; Spill and reload the result through the local frame. Below the five
; saved registers and return PC is the caller's old program stack top.
        MOVE A7,*A13,1
        MOVE *A13,A8,1
        MOVE *SP(192),A14,1
        MMFM SP,A0,A1,A2,A7,A13
        RETS 2

_leaf:
        MOVK 7,A8
        RETS 0
        .end

;--- layout.cmd
MEMORY
{
    CODE : origin = 01000h, length = 01000h
    DATA : origin = 02000h, length = 01000h
}

SECTIONS
{
    .text : {} > CODE
    .data : {} > DATA
}
