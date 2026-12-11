//===-- TMS340COFFDebug.h - TI COFF assembly debug records --------*- C++ -*-===//
//
// Part of the LLVM Project, under the Apache License v2.0 with LLVM Exceptions.
// See https://llvm.org/LICENSE.txt for license information.
// SPDX-License-Identifier: Apache-2.0 WITH LLVM-exception
//
//===----------------------------------------------------------------------===//

#ifndef LLVM_LIB_TARGET_TMS340_MCTARGETDESC_TMS340COFFDEBUG_H
#define LLVM_LIB_TARGET_TMS340_MCTARGETDESC_TMS340COFFDEBUG_H

#include "llvm/ADT/ArrayRef.h"
#include "llvm/ADT/SmallVector.h"
#include "llvm/ADT/StringRef.h"
#include "llvm/Support/SMLoc.h"
#include <cstdint>

namespace llvm {
class MCExpr;
class MCObjectWriter;

namespace TMS340 {

// TI Assembly Language Tools User's Guide, Appendix A, Tables A-11 and A-15.
enum COFFStorage : uint8_t {
  C_AUTO = 1,
  C_EXT = 2,
  C_STAT = 3,
  C_REG = 4,
  C_MOS = 8,
  C_ARG = 9,
  C_STRTAG = 10,
  C_MOU = 11,
  C_UNTAG = 12,
  C_TPDEF = 13,
  C_ENTAG = 15,
  C_MOE = 16,
  C_FIELD = 18,
  C_BLOCK = 100,
  C_FCN = 101,
  C_EOS = 102,
};

enum COFFType : uint16_t {
  T_STRUCT = 8,
  T_UNION = 9,
  T_ENUM = 10,
};

inline bool isCOFFFunction(uint16_t Type) { return (Type & 0x30) == 0x20; }

struct COFFDebugRecord {
  enum Kind {
    Symbol,
    FunctionBegin,
    FunctionEnd,
    Line,
    BlockBegin,
    BlockEnd,
    Tag,
    Member,
    EndTag
  } RecordKind;
  SMLoc Loc;
  StringRef Name;
  const MCExpr *Value = nullptr;
  // Index of the opening record or function symbol in the parsed sequence.
  size_t Related = 0;
  uint16_t Type = 0;
  uint16_t Size = 0;
  uint16_t LineNumber = 0;
  uint8_t Storage = 0;
  uint32_t RegisterMask = 0;
  uint32_t FrameSize = 0;
  StringRef TagName{};
  SmallVector<uint16_t, 4> Dimensions{};
};

void appendCOFFDebugRecords(MCObjectWriter &Writer,
                            ArrayRef<COFFDebugRecord> Records);

} // namespace TMS340
} // namespace llvm

#endif
