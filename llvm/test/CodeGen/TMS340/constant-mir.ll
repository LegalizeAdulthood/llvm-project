; RUN: llc -mtriple=tms340 -verify-machineinstrs -stop-after=finalize-isel < %S/constant.ll | FileCheck %s --check-prefix=MIR
; RUN: llc -mtriple=tms340 < %S/constant.ll | FileCheck %s --check-prefix=EXPORT

; EXPORT:       .text
; EXPORT:       .global _answer

; MIR-LABEL: name: answer
; MIR:       [[VALUE:%[0-9]+]]:gr32 = MOVIW 42
; MIR-NEXT:  $a8 = COPY {{(killed )?}}[[VALUE]]
; MIR-NEXT:  RETS 0, implicit-def{{( dead)?}} $sp, implicit $sp, implicit $a8
