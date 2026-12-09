//===--- TMS340.cpp - TMS340 Target Info
//-----------------------------------===//
//
// Part of the LLVM Project, under the Apache License v2.0 with LLVM Exceptions.
// See https://llvm.org/LICENSE.txt for license information.
// SPDX-License-Identifier: Apache-2.0 WITH LLVM-exception
//
//===----------------------------------------------------------------------===//

#include "TMS340.h"
#include "clang/Basic/Diagnostic.h"
#include "clang/Basic/MacroBuilder.h"
#include "clang/Basic/TargetBuiltins.h"

using namespace clang;
using namespace clang::targets;

static constexpr llvm::StringTable BuiltinStrings =
    CLANG_BUILTIN_STR_TABLE_START
#define BUILTIN CLANG_BUILTIN_STR_TABLE
#include "clang/Basic/BuiltinsTMS340.def"
    ;

static constexpr auto BuiltinInfos =
    Builtin::MakeInfos<TMS340::LastTSBuiltin - Builtin::FirstTSBuiltin>({
#define BUILTIN CLANG_BUILTIN_ENTRY
#include "clang/Basic/BuiltinsTMS340.def"
    });

llvm::SmallVector<Builtin::InfosShard>
TMS340TargetInfo::getTargetBuiltins() const {
  return {{&BuiltinStrings, BuiltinInfos}};
}

TMS340TargetInfo::TMS340TargetInfo(const llvm::Triple &Triple,
                                   const TargetOptions &)
    : TargetInfo(Triple) {
  TLSSupported = false;
  PointerWidth = IntWidth = LongWidth = 32;
  PointerAlign = ShortAlign = IntAlign = LongAlign = LongLongAlign = 8;
  FloatAlign = DoubleAlign = LongDoubleAlign = 8;
  HasUnalignedAccess = true;
  LongDoubleWidth = DoubleWidth;
  LongDoubleFormat = DoubleFormat;
  SuitableAlign = 32;
  SizeType = UnsignedInt;
  IntPtrType = PtrDiffType = SignedInt;
  resetDataLayout();
}

unsigned TMS340TargetInfo::getMinGlobalAlign(uint64_t Size, bool) const {
  return Size >= 32 ? 32 : 16;
}

void TMS340TargetInfo::getTargetDefines(const LangOptions &,
                                        MacroBuilder &Builder) const {
  Builder.defineMacro("__TMS340__");
  Builder.defineMacro("__SOFTFP__");
  Builder.defineMacro(IsTMS34020 ? "__TMS34020__" : "__TMS34010__");
}

bool TMS340TargetInfo::setCPU(StringRef Name) {
  if (!isValidCPUName(Name))
    return false;
  IsTMS34020 = Name == "tms34020";
  return true;
}

void TMS340TargetInfo::fillValidCPUList(
    SmallVectorImpl<StringRef> &Values) const {
  Values.append({"tms34010", "tms34020"});
}

bool TMS340TargetInfo::hasFeature(StringRef Feature) const {
  return Feature == "tms340" ||
         Feature == (IsTMS34020 ? "tms34020" : "tms34010");
}

bool TMS340TargetInfo::handleTargetFeatures(std::vector<std::string> &Features,
                                            DiagnosticsEngine &Diags) {
  for (StringRef Feature : Features) {
    if (Feature == "+ti-coff" ||
        Feature == (IsTMS34020 ? "+tms34020" : "-tms34020"))
      continue;
    Diags.Report(diag::err_invalid_feature_combination)
        << ("unsupported TMS340 code generation feature '" + Feature + "'")
               .str();
    return false;
  }
  return true;
}
