//===-- TMS340MCTargetDesc.h - MC enums------------------------------------===//
//------------------------------------------------===//
//
//
// Part of the LLVM Project, under the Apache License v2.0 with LLVM Exceptions.
// See https://llvm.org/LICENSE.txt for license information.
// SPDX-License-Identifier: Apache-2.0 WITH LLVM-exception
//===----------------------------------------------------------------------===//

#ifndef LLVM_LIB_TARGET_TMS340_MCTARGETDESC_TMS340MCTARGETDESC_H
#define LLVM_LIB_TARGET_TMS340_MCTARGETDESC_TMS340MCTARGETDESC_H

#include "llvm/MC/MCRegister.h"

#define GET_REGINFO_ENUM
#include "TMS340GenRegisterInfo.inc"

#define GET_INSTRINFO_ENUM
#include "TMS340GenInstrInfo.inc"

#define GET_SUBTARGETINFO_ENUM
#include "TMS340GenSubtargetInfo.inc"

namespace llvm::TMS340 {
inline constexpr unsigned AbsoluteJumpOpcodes[] = {
    JAUC, JAP,  JALS, JAHI, JALT, JAGE, JALE, JAGT,
    JALO, JAHS, JAEQ, JANE, JAV,  JANV, JAN,  JANN};
} // namespace llvm::TMS340

#endif
