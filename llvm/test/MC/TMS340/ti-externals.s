; RUN: split-file %s %t
; RUN: llvm-mc -triple=tms340 -mcpu=tms34010 -filetype=obj %t/def.s -o %t/def10.obj
; RUN: llvm-mc -triple=tms340 -mcpu=tms34010 -filetype=obj %t/ref.s -o %t/ref10.obj
; RUN: %python %S/Inputs/print-ti-coff.py %t/def10.obj | FileCheck %s --check-prefix=DEF
; RUN: %python %S/Inputs/print-ti-coff.py %t/ref10.obj | FileCheck %s --check-prefix=REF --implicit-check-not=unused_global
; RUN: llvm-mc -triple=tms340 -mcpu=tms34010 -filetype=obj -verify %t/bad.s -o %t/bad10.obj
; RUN: llvm-mc -triple=tms340 -mcpu=tms34020 -filetype=obj %t/def.s -o %t/def20.obj
; RUN: llvm-mc -triple=tms340 -mcpu=tms34020 -filetype=obj %t/ref.s -o %t/ref20.obj
; RUN: %python %S/Inputs/print-ti-coff.py %t/def20.obj | FileCheck %s --check-prefix=DEF
; RUN: %python %S/Inputs/print-ti-coff.py %t/ref20.obj | FileCheck %s --check-prefix=REF --implicit-check-not=unused_global
; RUN: llvm-mc -triple=tms340 -mcpu=tms34020 -filetype=obj -verify %t/bad.s -o %t/bad20.obj

; DEF-DAG: routine value=0 section=1 type=0 storage=2 aux=0
; DEF-DAG: alternate value=16 section=1 type=0 storage=2 aux=0
; REF-DAG: routine value=0 section=0 type=0 storage=2 aux=0
; REF-DAG: alternate value=0 section=0 type=0 storage=2 aux=0
; REF-DAG: unused_ref value=0 section=0 type=0 storage=2 aux=0

;--- def.s
        .def routine
        .global alternate
routine:
        NOP
alternate:
        NOP

;--- ref.s
        .ref routine, unused_ref
        .global alternate, unused_global
        MOVE @routine,A0
        MOVE @alternate,A1

;--- bad.s
        .def missing ; expected-error {{symbol declared with .def is undefined: missing}}
        .ref local_import ; expected-error {{symbol declared with .ref is defined: local_import}}
local_import:
        NOP
