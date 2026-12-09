; RUN: llc -mtriple=tms340 -mcpu=tms34010 -O0 -verify-machineinstrs -stop-after=finalize-isel < %s | FileCheck %s --check-prefix=MIR
; RUN: llc -mtriple=tms340 -mcpu=tms34020 -O2 -verify-machineinstrs -stop-after=finalize-isel < %s | FileCheck %s --check-prefix=MIR
; RUN: llc -mtriple=tms340 -mcpu=tms34010 -filetype=obj %s -o %t.obj
; RUN: %python %S/../../MC/TMS340/Inputs/print-ti-coff.py %t.obj | FileCheck %s --check-prefix=COFF

; MIR-LABEL: name: answer
; MIR:       [[OLD:%[0-9]+]]:gr32 = MOVEar @counter, 1, implicit-def{{( dead)?}} $st, implicit $field1 :: (volatile {{(dereferenceable )?}}load (s32) from @counter)
; MIR-NEXT:  [[NEXT:%[0-9]+]]:gr32 = {{(nsw )?}}ADDK [[OLD]], 1
; MIR-NEXT:  MOVEra @counter, [[NEXT]], 1, implicit $field1 :: (volatile store (s32) into @counter)

; COFF:      .text paddr=0 vaddr=0 bits=128 {{.*}} reloc={{[0-9]+}}/2
; COFF-NEXT:   data a8070000000028108807000000006009
; COFF:      .bss paddr=0 vaddr=0 bits=32 raw=0 reloc=0/0 line=0/0 flags=0580
; COFF-NEXT: .cinit paddr=0 vaddr=0 bits=80 {{.*}} reloc={{[0-9]+}}/1
; COFF-NEXT:   data 02000000000029000000
; COFF:      _counter value=0 section=2 type=0 storage=2

@counter = global i32 41, align 4

define i32 @answer() {
  %old = load volatile i32, ptr @counter, align 4
  %next = add nsw i32 %old, 1
  store volatile i32 %next, ptr @counter, align 4
  ret i32 %next
}
