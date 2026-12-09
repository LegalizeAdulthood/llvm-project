//===--- TMS340.cpp - TMS340 Target Info
//-----------------------------------===//
//
// Part of the LLVM Project, under the Apache License v2.0 with LLVM Exceptions.
// See https://llvm.org/LICENSE.txt for license information.
// SPDX-License-Identifier: Apache-2.0 WITH LLVM-exception
//
//===----------------------------------------------------------------------===//

#include "TMS340.h"
#include "clang/Basic/MacroBuilder.h"

using namespace clang;
using namespace clang::targets;

TMS340TargetInfo::TMS340TargetInfo(const llvm::Triple &Triple,
                                   const TargetOptions &)
    : TargetInfo(Triple) {
  TLSSupported = false;
  PointerWidth = PointerAlign = 32;
  IntWidth = IntAlign = LongWidth = LongAlign = 32;
  LongLongAlign = DoubleAlign = LongDoubleAlign = 32;
  LongDoubleWidth = DoubleWidth;
  LongDoubleFormat = DoubleFormat;
  SuitableAlign = 32;
  SizeType = UnsignedInt;
  IntPtrType = PtrDiffType = SignedInt;
  resetDataLayout();
}

void TMS340TargetInfo::getTargetDefines(const LangOptions &,
                                        MacroBuilder &Builder) const {
  Builder.defineMacro("__TMS340__");
  Builder.defineMacro("__TMS34010__");
}

void TMS340TargetInfo::fillValidCPUList(
    SmallVectorImpl<StringRef> &Values) const {
  Values.push_back("tms34010");
}

bool TMS340TargetInfo::hasFeature(StringRef Feature) const {
  return Feature == "tms340" || Feature == "tms34010";
}
