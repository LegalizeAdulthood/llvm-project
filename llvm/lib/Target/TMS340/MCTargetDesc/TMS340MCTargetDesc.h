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

#include "llvm/MC/MCFixup.h"
#include "llvm/MC/MCRegister.h"
#include <memory>
#include <optional>

#define GET_REGINFO_ENUM
#include "TMS340GenRegisterInfo.inc"

#define GET_INSTRINFO_ENUM
#define GET_INSTRINFO_MC_HELPER_DECLS
#include "TMS340GenInstrInfo.inc"

#define GET_SUBTARGETINFO_ENUM
#include "TMS340GenSubtargetInfo.inc"

namespace llvm {
class MCObjectWriter;
class MCSection;
class MCSymbol;
class raw_pwrite_stream;

std::unique_ptr<MCObjectWriter>
createTMS340COFFObjectWriter(raw_pwrite_stream &OS, bool IsTMS34020);
void setTMS340COFFSymbolBitOffset(MCObjectWriter &Writer, const MCSymbol &Sym,
                                  int8_t Offset);
std::optional<uint64_t>
getTMS340COFFSymbolBitAddress(const MCObjectWriter &Writer,
                              const MCSymbol &Sym);
void setTMS340COFFOptionalImport(MCObjectWriter &Writer, const MCSymbol &Sym);
void setTMS340COFFCacheAlignment(MCObjectWriter &Writer, const MCSection &Sec);
} // namespace llvm

namespace llvm::TMS340 {
enum FixupKind : MCFixupKind {
  fixup_tms340_bitaddr32 = FirstTargetFixupKind,
  fixup_tms340_rel16,
  fixup_tms340_dsjs,
  fixup_tms340_rel8,
  fixup_tms340_rel16_relax,
  fixup_tms340_complement32,
  fixup_tms340_field32_start,
  fixup_tms340_field32_cont = fixup_tms340_field32_start + 8,
  fixup_tms340_field32_end = fixup_tms340_field32_cont + 8,
};

inline bool isPackedFieldFixup(MCFixupKind Kind) {
  return Kind > fixup_tms340_field32_start && Kind < fixup_tms340_field32_end;
}

inline unsigned getPackedFieldShift(MCFixupKind Kind) {
  return (Kind - fixup_tms340_field32_start) % 8;
}

inline constexpr unsigned AbsoluteJumpOpcodes[] = {
    JAUC, JAP,  JALS, JAHI, JALT, JAGE, JALE, JAGT,
    JALO, JAHS, JAEQ, JANE, JAV,  JANV, JAN,  JANN};
inline constexpr unsigned ShortJumpOpcodes[] = {
    JRUC, JRP,  JRLS, JRHI, JRLT, JRGE, JRLE, JRGT,
    JRLO, JRHS, JREQ, JRNE, JRV,  JRNV, JRN,  JRNN};
inline constexpr unsigned LongJumpOpcodes[] = {
    JRUCL, JRPL,  JRLSL, JRHIL, JRLTL, JRGEL, JRLEL, JRGTL,
    JRLOL, JRHSL, JREQL, JRNEL, JRVL,  JRNVL, JRNL,  JRNNL};
// A direction bit with zero magnitude has no signed integer equivalent.
inline constexpr int DSJSBackwardZero = -32;
} // namespace llvm::TMS340

#endif
