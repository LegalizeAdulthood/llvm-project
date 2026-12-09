; RUN: llvm-mc -triple=tms340 -mcpu=tms34010 -mattr=-ti-coff -filetype=obj %s -o %t.o
; RUN: llvm-mc -triple=tms340 -mcpu=tms34020 -mattr=-ti-coff -filetype=obj %s -o %t.20.o
; RUN: diff %t.o %t.20.o
; RUN: llvm-readobj --file-header --sections %t.o | FileCheck %s --check-prefix=OBJ
; RUN: llvm-objcopy --change-section-address=.text=0x200 %t.o %t.placed.o
; RUN: llvm-readobj --sections %t.placed.o | FileCheck %s --check-prefix=PLACED
; RUN: llvm-objcopy -j .text -O ihex %t.placed.o %t.hex
; RUN: FileCheck %s --check-prefix=HEX < %t.hex
; RUN: llvm-objcopy -I ihex -O binary %t.hex %t.bin
; RUN: %python -c "import sys; print(open(sys.argv[1], 'rb').read().hex())" %t.bin \
; RUN:   | llvm-mc -triple=tms340 -disassemble --hex | FileCheck %s --check-prefix=DIS

; OBJ:      Class: 32-bit
; OBJ:      DataEncoding: LittleEndian
; OBJ:      Type: Relocatable
; OBJ:      Machine: EM_NONE
; OBJ:      Name: .text
; OBJ:      Address: 0x0
; OBJ:      Size: 2

; PLACED:   Name: .text
; PLACED:   Address: 0x200
; PLACED:   Size: 2

; Intel HEX data record: two bytes at 0x0200, payload b3 18, checksum 31.
; HEX:      :02020000B31831
; HEX-NEXT: :00000001FF

; DIS: MOVK 5, B3{{$}}
        MOVK 5, B3
