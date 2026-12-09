; RUN: llvm-mc -triple=tms340 -mcpu=tms34010 -show-encoding %s | FileCheck %s --check-prefix=ENC
; RUN: echo 80 c0 78 56 34 12 80 c1 00 00 00 00 80 c2 00 00 00 00 80 c3 00 00 00 00 80 c4 00 00 00 00 80 c5 00 00 00 00 80 c6 00 00 00 00 80 c7 00 00 00 00 80 c8 00 00 00 00 80 c9 00 00 00 00 80 ca 00 00 00 00 80 cb 00 00 00 00 80 cc 00 00 00 00 80 cd 00 00 00 00 80 ce 00 00 00 00 80 cf 00 00 00 00 80 c2 01 00 00 00 80 c3 01 00 00 00 80 c4 01 00 00 00 80 c5 01 00 00 00 80 c8 01 00 00 00 80 c8 01 00 00 00 80 c8 01 00 00 00 80 c9 01 00 00 00 80 c9 01 00 00 00 80 c9 01 00 00 00 80 c9 01 00 00 00 80 ca 01 00 00 00 80 ca 01 00 00 00 80 cb 01 00 00 00 80 cb 01 00 00 00 80 cc 01 00 00 00 80 cd 01 00 00 00 80 ce 01 00 00 00 80 cf 01 00 00 00 80 c9 ff ff ff ff | llvm-mc -triple=tms340 -mcpu=tms34010 -disassemble --hex > %t
; RUN: FileCheck %s --check-prefix=DIS < %t
; RUN: llvm-mc -triple=tms340 -mcpu=tms34010 -show-encoding < %t | FileCheck %s --check-prefix=ENC

; RUN: llvm-mc -triple=tms340 -mcpu=tms34020 -show-encoding %s | FileCheck %s --check-prefix=ENC
; RUN: echo 80 c0 78 56 34 12 80 c1 00 00 00 00 80 c2 00 00 00 00 80 c3 00 00 00 00 80 c4 00 00 00 00 80 c5 00 00 00 00 80 c6 00 00 00 00 80 c7 00 00 00 00 80 c8 00 00 00 00 80 c9 00 00 00 00 80 ca 00 00 00 00 80 cb 00 00 00 00 80 cc 00 00 00 00 80 cd 00 00 00 00 80 ce 00 00 00 00 80 cf 00 00 00 00 80 c2 01 00 00 00 80 c3 01 00 00 00 80 c4 01 00 00 00 80 c5 01 00 00 00 80 c8 01 00 00 00 80 c8 01 00 00 00 80 c8 01 00 00 00 80 c9 01 00 00 00 80 c9 01 00 00 00 80 c9 01 00 00 00 80 c9 01 00 00 00 80 ca 01 00 00 00 80 ca 01 00 00 00 80 cb 01 00 00 00 80 cb 01 00 00 00 80 cc 01 00 00 00 80 cd 01 00 00 00 80 ce 01 00 00 00 80 cf 01 00 00 00 80 c9 ff ff ff ff | llvm-mc -triple=tms340 -mcpu=tms34020 -disassemble --hex > %t
; RUN: FileCheck %s --check-prefix=DIS < %t
; RUN: llvm-mc -triple=tms340 -mcpu=tms34020 -show-encoding < %t | FileCheck %s --check-prefix=ENC

; Independent opcode words from the TI Jump Absolute Conditional table.

; ENC:      JAUC 305419896{{.*}}encoding: [0x80,0xc0,0x78,0x56,0x34,0x12]
; ENC-NEXT: JAP 0{{.*}}encoding: [0x80,0xc1,0x00,0x00,0x00,0x00]
; ENC-NEXT: JALS 0{{.*}}encoding: [0x80,0xc2,0x00,0x00,0x00,0x00]
; ENC-NEXT: JAHI 0{{.*}}encoding: [0x80,0xc3,0x00,0x00,0x00,0x00]
; ENC-NEXT: JALT 0{{.*}}encoding: [0x80,0xc4,0x00,0x00,0x00,0x00]
; ENC-NEXT: JAGE 0{{.*}}encoding: [0x80,0xc5,0x00,0x00,0x00,0x00]
; ENC-NEXT: JALE 0{{.*}}encoding: [0x80,0xc6,0x00,0x00,0x00,0x00]
; ENC-NEXT: JAGT 0{{.*}}encoding: [0x80,0xc7,0x00,0x00,0x00,0x00]
; ENC-NEXT: JALO 0{{.*}}encoding: [0x80,0xc8,0x00,0x00,0x00,0x00]
; ENC-NEXT: JAHS 0{{.*}}encoding: [0x80,0xc9,0x00,0x00,0x00,0x00]
; ENC-NEXT: JAEQ 0{{.*}}encoding: [0x80,0xca,0x00,0x00,0x00,0x00]
; ENC-NEXT: JANE 0{{.*}}encoding: [0x80,0xcb,0x00,0x00,0x00,0x00]
; ENC-NEXT: JAV 0{{.*}}encoding: [0x80,0xcc,0x00,0x00,0x00,0x00]
; ENC-NEXT: JANV 0{{.*}}encoding: [0x80,0xcd,0x00,0x00,0x00,0x00]
; ENC-NEXT: JAN 0{{.*}}encoding: [0x80,0xce,0x00,0x00,0x00,0x00]
; ENC-NEXT: JANN 0{{.*}}encoding: [0x80,0xcf,0x00,0x00,0x00,0x00]
; ENC-NEXT: JALS 1{{.*}}encoding: [0x80,0xc2,0x01,0x00,0x00,0x00]
; ENC-NEXT: JAHI 1{{.*}}encoding: [0x80,0xc3,0x01,0x00,0x00,0x00]
; ENC-NEXT: JALT 1{{.*}}encoding: [0x80,0xc4,0x01,0x00,0x00,0x00]
; ENC-NEXT: JAGE 1{{.*}}encoding: [0x80,0xc5,0x01,0x00,0x00,0x00]
; ENC-NEXT: JALO 1{{.*}}encoding: [0x80,0xc8,0x01,0x00,0x00,0x00]
; ENC-NEXT: JALO 1{{.*}}encoding: [0x80,0xc8,0x01,0x00,0x00,0x00]
; ENC-NEXT: JALO 1{{.*}}encoding: [0x80,0xc8,0x01,0x00,0x00,0x00]
; ENC-NEXT: JAHS 1{{.*}}encoding: [0x80,0xc9,0x01,0x00,0x00,0x00]
; ENC-NEXT: JAHS 1{{.*}}encoding: [0x80,0xc9,0x01,0x00,0x00,0x00]
; ENC-NEXT: JAHS 1{{.*}}encoding: [0x80,0xc9,0x01,0x00,0x00,0x00]
; ENC-NEXT: JAHS 1{{.*}}encoding: [0x80,0xc9,0x01,0x00,0x00,0x00]
; ENC-NEXT: JAEQ 1{{.*}}encoding: [0x80,0xca,0x01,0x00,0x00,0x00]
; ENC-NEXT: JAEQ 1{{.*}}encoding: [0x80,0xca,0x01,0x00,0x00,0x00]
; ENC-NEXT: JANE 1{{.*}}encoding: [0x80,0xcb,0x01,0x00,0x00,0x00]
; ENC-NEXT: JANE 1{{.*}}encoding: [0x80,0xcb,0x01,0x00,0x00,0x00]
; ENC-NEXT: JAV 1{{.*}}encoding: [0x80,0xcc,0x01,0x00,0x00,0x00]
; ENC-NEXT: JANV 1{{.*}}encoding: [0x80,0xcd,0x01,0x00,0x00,0x00]
; ENC-NEXT: JAN 1{{.*}}encoding: [0x80,0xce,0x01,0x00,0x00,0x00]
; ENC-NEXT: JANN 1{{.*}}encoding: [0x80,0xcf,0x01,0x00,0x00,0x00]
; ENC-NEXT: JAHS 4294967295{{.*}}encoding: [0x80,0xc9,0xff,0xff,0xff,0xff]

; DIS:      JAUC 305419896{{$}}
; DIS-NEXT: JAP 0{{$}}
; DIS-NEXT: JALS 0{{$}}
; DIS-NEXT: JAHI 0{{$}}
; DIS-NEXT: JALT 0{{$}}
; DIS-NEXT: JAGE 0{{$}}
; DIS-NEXT: JALE 0{{$}}
; DIS-NEXT: JAGT 0{{$}}
; DIS-NEXT: JALO 0{{$}}
; DIS-NEXT: JAHS 0{{$}}
; DIS-NEXT: JAEQ 0{{$}}
; DIS-NEXT: JANE 0{{$}}
; DIS-NEXT: JAV 0{{$}}
; DIS-NEXT: JANV 0{{$}}
; DIS-NEXT: JAN 0{{$}}
; DIS-NEXT: JANN 0{{$}}
; DIS-NEXT: JALS 1{{$}}
; DIS-NEXT: JAHI 1{{$}}
; DIS-NEXT: JALT 1{{$}}
; DIS-NEXT: JAGE 1{{$}}
; DIS-NEXT: JALO 1{{$}}
; DIS-NEXT: JALO 1{{$}}
; DIS-NEXT: JALO 1{{$}}
; DIS-NEXT: JAHS 1{{$}}
; DIS-NEXT: JAHS 1{{$}}
; DIS-NEXT: JAHS 1{{$}}
; DIS-NEXT: JAHS 1{{$}}
; DIS-NEXT: JAEQ 1{{$}}
; DIS-NEXT: JAEQ 1{{$}}
; DIS-NEXT: JANE 1{{$}}
; DIS-NEXT: JANE 1{{$}}
; DIS-NEXT: JAV 1{{$}}
; DIS-NEXT: JANV 1{{$}}
; DIS-NEXT: JAN 1{{$}}
; DIS-NEXT: JANN 1{{$}}
; DIS-NEXT: JAHS 4294967295{{$}}

        JAUC 0x12345678
        JAP 0
        JALS 0
        JAHI 0
        JALT 0
        JAGE 0
        JALE 0
        JAGT 0
        JALO 0
        JAHS 0
        JAEQ 0
        JANE 0
        JAV 0
        JANV 0
        JAN 0
        JANN 0
        jayle 1
        jaygt 1
        jaxle 1
        jaxgt 1
        jac 1
        jab 1
        jayn 1
        janc 1
        janb 1
        jaync 1
        jaynn 1
        jaz 1
        jayz 1
        janz 1
        jaynz 1
        jaxn 1
        jaxnn 1
        jaxz 1
        jaxnz 1
        JAHS 4294967295
