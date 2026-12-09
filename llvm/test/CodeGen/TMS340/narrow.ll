; RUN: llc -mtriple=tms340 -mcpu=tms34010 -O0 -verify-machineinstrs -stop-after=finalize-isel < %s | FileCheck %s --check-prefix=MIR
; RUN: llc -mtriple=tms340 -mcpu=tms34020 -O2 -verify-machineinstrs -stop-after=finalize-isel < %s | FileCheck %s --check-prefix=MIR
; RUN: llc -mtriple=tms340 -mcpu=tms34010 -filetype=obj %s -o %t.obj
; RUN: %python %S/../../MC/TMS340/Inputs/print-ti-coff.py %t.obj | FileCheck %s --check-prefix=COFF

; COFF: .bss paddr=0 vaddr=0 bits=64 raw=0 {{.*}} flags=0580
; COFF: .cinit paddr=0 vaddr=0 bits=208
; COFF-NEXT: data 010000000000800001001000000000800200200000000a000000

@byte = global i8 -128, align 2
@half = global i16 -32768, align 2
@wide = global i32 10, align 4

declare void @clobber()

define i32 @mixed() {
; MIR-LABEL: name: mixed
; MIR: MOVBar @byte, {{.*}}(volatile {{.*}}load (s8) from @byte, align 2)
; MIR: LoadNarrowGlobal @byte, 8, 0, {{.*}}$field0
; MIR: CALLA @clobber, {{.*}}$field0{{.*}}$field1
; MIR: LoadNarrowGlobal @half, 16, 1, {{.*}}(volatile {{.*}}load (s16) from @half)
; MIR: LoadNarrowGlobal @half, 16, 0, {{.*}}$field0
; MIR: StoreNarrowGlobal @half, {{.*}}, 16, 0, {{.*}}(volatile {{.*}}store (s16) into @half)
; MIR: MOVEar @wide, 1, {{.*}}implicit $field1

  %sa = load volatile i8, ptr @byte, align 2
  %s = sext i8 %sa to i32
  %ua = load volatile i8, ptr @byte, align 2
  %u = zext i8 %ua to i32
  call void @clobber()
  %sh = load volatile i16, ptr @half, align 2
  %x = sext i16 %sh to i32
  %uh = load volatile i16, ptr @half, align 2
  %y = zext i16 %uh to i32
  %sum0 = add i32 %s, %u
  %sum1 = add i32 %x, %y
  %sum2 = add i32 %sum0, %sum1
  %trunc = trunc i32 %sum2 to i16
  store volatile i16 %trunc, ptr @half, align 2
  %w = load volatile i32, ptr @wide, align 4
  %r = add i32 %sum2, %w
  ret i32 %r
}
