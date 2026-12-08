; RUN: llvm-mc -triple=tms340 -mcpu=tms34010 -show-encoding -verify %s | FileCheck %s --check-prefix=ENC
; RUN: echo 00 0b ff 7f 1e 0b 00 80 33 0b 00 80 00 00 2f 0b 02 00 00 00 00 0b 10 00 \
; RUN:   e0 0b ff 7f fe 0b 00 80 13 0d 87 a9 cb ed 00 0d 00 00 00 00 0f 0d 00 80 00 00 \
; RUN:   f0 0b ff 7f 40 0b fe ff 50 0b 01 00 7f 0b ff 7f ff ff 70 0b fe ff ff ff \
; RUN:   6e 0b ff ff ff 7f 50 0b ff ff b3 18 \
; RUN:   | llvm-mc -triple=tms340 -mcpu=tms34010 -disassemble --hex > %t
; RUN: FileCheck %s --check-prefix=DIS < %t
; RUN: llvm-mc -triple=tms340 -mcpu=tms34010 -show-encoding < %t | FileCheck %s --check-prefix=ENC

; RUN: llvm-mc -triple=tms340 -mcpu=tms34020 -show-encoding -verify %s | FileCheck %s --check-prefix=ENC
; RUN: echo 00 0b ff 7f 1e 0b 00 80 33 0b 00 80 00 00 2f 0b 02 00 00 00 00 0b 10 00 \
; RUN:   e0 0b ff 7f fe 0b 00 80 13 0d 87 a9 cb ed 00 0d 00 00 00 00 0f 0d 00 80 00 00 \
; RUN:   f0 0b ff 7f 40 0b fe ff 50 0b 01 00 7f 0b ff 7f ff ff 70 0b fe ff ff ff \
; RUN:   6e 0b ff ff ff 7f 50 0b ff ff b3 18 \
; RUN:   | llvm-mc -triple=tms340 -mcpu=tms34020 -disassemble --hex > %t
; RUN: FileCheck %s --check-prefix=DIS < %t
; RUN: llvm-mc -triple=tms340 -mcpu=tms34020 -show-encoding < %t | FileCheck %s --check-prefix=ENC

; RUN: llvm-mc -triple=tms340 -show-inst -verify %s | FileCheck %s --check-prefix=MC
; RUN: echo 00 0b ff 7f 13 0d 87 a9 cb ed 40 0b fe ff \
; RUN:   | llvm-mc -triple=tms340 -disassemble --hex -show-inst | FileCheck %s --check-prefix=MC

; MC:      <MCInst #{{[0-9]+}} ADDIW
; MC-NEXT: <MCOperand Reg:A0>
; MC-NEXT: <MCOperand Reg:A0>
; MC-NEXT: <MCOperand Imm:32767>>
; MC:      <MCInst #{{[0-9]+}} SUBIL
; MC-NEXT: <MCOperand Reg:B3>
; MC-NEXT: <MCOperand Reg:B3>
; MC-NEXT: <MCOperand Imm:305419896>>
; MC:      <MCInst #{{[0-9]+}} CMPIW
; MC-NEXT: <MCOperand Reg:A0>
; MC-NEXT: <MCOperand Imm:1>>

; TI TMS34010 User's Guide, pp. 12-38--12-39, 12-54--12-55, 12-249--12-250.
; TI TMS34020 User's Guide, pp. 13-35--13-36, 13-81--13-82, 13-243--13-244.
; The base opcode words are 0B00/0B20 (ADDI), 0BE0/0D00 (SUBI),
; and 0B40/0B60 (CMPI). SUBI and CMPI complement the immediate bytes.
; The low word comes first. MOVK checks the final instruction boundary.

; ENC:      ADDI 32767, A0, W{{.*}}encoding: [0x00,0x0b,0xff,0x7f]
; ENC-NEXT: ADDI -32768, B14, W{{.*}}encoding: [0x1e,0x0b,0x00,0x80]
; ENC-NEXT: ADDI 32768, B3{{.*}}encoding: [0x33,0x0b,0x00,0x80,0x00,0x00]
; ENC-NEXT: ADDI 2, SP, L{{.*}}encoding: [0x2f,0x0b,0x02,0x00,0x00,0x00]
; ENC-NEXT: ADDI 16, A0, W{{.*}}encoding: [0x00,0x0b,0x10,0x00]
; ENC-NEXT: SUBI -32768, A0, W{{.*}}encoding: [0xe0,0x0b,0xff,0x7f]
; ENC-NEXT: SUBI 32767, B14, W{{.*}}encoding: [0xfe,0x0b,0x00,0x80]
; ENC-NEXT: SUBI 305419896, B3{{.*}}encoding: [0x13,0x0d,0x87,0xa9,0xcb,0xed]
; ENC-NEXT: SUBI -1, A0, L{{.*}}encoding: [0x00,0x0d,0x00,0x00,0x00,0x00]
; ENC-NEXT: SUBI -32769, SP{{.*}}encoding: [0x0f,0x0d,0x00,0x80,0x00,0x00]
; ENC-NEXT: SUBI -32768, B0, W{{.*}}encoding: [0xf0,0x0b,0xff,0x7f]
; ENC-NEXT: CMPI 1, A0, W{{.*}}encoding: [0x40,0x0b,0xfe,0xff]
; ENC-NEXT: CMPI -2, B0, W{{.*}}encoding: [0x50,0x0b,0x01,0x00]
; ENC-NEXT: CMPI 32768, B15{{.*}}encoding: [0x7f,0x0b,0xff,0x7f,0xff,0xff]
; ENC-NEXT: CMPI 1, B0, L{{.*}}encoding: [0x70,0x0b,0xfe,0xff,0xff,0xff]
; ENC-NEXT: CMPI -2147483648, A14{{.*}}encoding: [0x6e,0x0b,0xff,0xff,0xff,0x7f]
; ENC-NEXT: CMPI 0, B0, W{{.*}}encoding: [0x50,0x0b,0xff,0xff]
; ENC-NEXT: MOVK 5, B3{{.*}}encoding: [0xb3,0x18]

; DIS:      ADDI 32767, A0, W{{$}}
; DIS-NEXT: ADDI -32768, B14, W{{$}}
; DIS-NEXT: ADDI 32768, B3{{$}}
; DIS-NEXT: ADDI 2, SP, L{{$}}
; DIS-NEXT: ADDI 16, A0, W{{$}}
; DIS-NEXT: SUBI -32768, A0, W{{$}}
; DIS-NEXT: SUBI 32767, B14, W{{$}}
; DIS-NEXT: SUBI 305419896, B3{{$}}
; DIS-NEXT: SUBI -1, A0, L{{$}}
; DIS-NEXT: SUBI -32769, SP{{$}}
; DIS-NEXT: SUBI -32768, B0, W{{$}}
; DIS-NEXT: CMPI 1, A0, W{{$}}
; DIS-NEXT: CMPI -2, B0, W{{$}}
; DIS-NEXT: CMPI 32768, B15{{$}}
; DIS-NEXT: CMPI 1, B0, L{{$}}
; DIS-NEXT: CMPI -2147483648, A14{{$}}
; DIS-NEXT: CMPI 0, B0, W{{$}}
; DIS-NEXT: MOVK 5, B3{{$}}

        ADDI 32767, A0
        ADDI -32768, B14, w
        ADDI 8000h, B3
        ADDI 2, A15, L
; expected-warning@+1 {{ADDI immediate truncated to 16 bits}}
        ADDI 0FFFF0010h, A0, W
        SUBI -32768, A0
        SUBI 32767, B14, W
        SUBI 12345678h, B3
        SUBI 0FFFFh, A0, l
        SUBI -32769, SP
; expected-warning@+1 {{SUBI immediate truncated to 16 bits}}
        SUBI 32768, B0, W
        CMPI 1, A0
        CMPI -2, B0
        CMPI 8000h, B15
        CMPI 1, B0, L
        CMPI -2147483648, A14
; expected-warning@+1 {{CMPI immediate truncated to 16 bits}}
        CMPI 65536, B0, W
        MOVK 5, B3
