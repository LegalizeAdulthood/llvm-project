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
#include "llvm/ADT/STLExtras.h"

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

ArrayRef<const char *> TMS340TargetInfo::getGCCRegNames() const {
  static constexpr const char *Names[] = {
      "a0",  "a1",  "a2",  "a3",  "a4",  "a5",  "a6", "a7", "a8",
      "a9",  "a10", "a11", "a12", "a13", "a14", "sp", "b0", "b1",
      "b2",  "b3",  "b4",  "b5",  "b6",  "b7",  "b8", "b9", "b10",
      "b11", "b12", "b13", "b14", "st",  "f0"};
  return Names;
}

ArrayRef<TargetInfo::GCCRegAlias> TMS340TargetInfo::getGCCRegAliases() const {
#define TMS340_REG_ALIASES(N)                                                  \
  {{"A" #N}, "a" #N}, { {"B" #N}, "b" #N }
  static constexpr GCCRegAlias Aliases[] = {
      TMS340_REG_ALIASES(0),  TMS340_REG_ALIASES(1),
      TMS340_REG_ALIASES(2),  TMS340_REG_ALIASES(3),
      TMS340_REG_ALIASES(4),  TMS340_REG_ALIASES(5),
      TMS340_REG_ALIASES(6),  TMS340_REG_ALIASES(7),
      TMS340_REG_ALIASES(8),  TMS340_REG_ALIASES(9),
      TMS340_REG_ALIASES(10), TMS340_REG_ALIASES(11),
      TMS340_REG_ALIASES(12), TMS340_REG_ALIASES(13),
      TMS340_REG_ALIASES(14), {{"SP", "A15", "a15", "B15", "b15"}, "sp"},
      {{"ST"}, "st"},         {{"F0"}, "f0"}};
#undef TMS340_REG_ALIASES
  return Aliases;
}

bool TMS340TargetInfo::validateLocalRegisterVariable(StringRef RegName) const {
  return llvm::is_contained(getGCCRegNames().take_front(13), RegName);
}

bool TMS340TargetInfo::validateGlobalRegisterVariable(
    StringRef, unsigned, bool &HasSizeMismatch) const {
  HasSizeMismatch = false;
  return false;
}

bool TMS340TargetInfo::validateAsmConstraint(const char *&Name,
                                             ConstraintInfo &Info) const {
  switch (*Name) {
  case 'I':
    Info.setRequiresImmediate(1, 32);
    return true;
  case 'J':
    Info.setRequiresImmediate(-32768, 32767);
    return true;
  default:
    return false;
  }
}

bool TMS340TargetInfo::validateInputSize(const llvm::StringMap<bool> &,
                                         StringRef Constraint,
                                         unsigned Size) const {
  SmallVector<StringRef, 2> Alternatives;
  Constraint.split(Alternatives, ',');
  return Size <= 32 && llvm::all_of(Alternatives, [](StringRef Alternative) {
           // Ignore an alternative's comment and the name of a matching output.
           Alternative = Alternative.split('#').first;
           if (Alternative.starts_with("["))
             Alternative = Alternative.split(']').second;
           return Alternative.find_first_of("moV<>gXEF") == StringRef::npos;
         });
}

bool TMS340TargetInfo::validateOutputSize(
    const llvm::StringMap<bool> &FeatureMap, StringRef Constraint,
    unsigned Size) const {
  return validateInputSize(FeatureMap, Constraint, Size);
}

bool TMS340TargetInfo::handleTargetFeatures(std::vector<std::string> &Features,
                                            DiagnosticsEngine &Diags) {
  for (StringRef Feature : Features) {
    if (Feature == "+ti-coff" || Feature == "-tms34082" ||
        (IsTMS34020 && Feature == "+tms34082") ||
        Feature == (IsTMS34020 ? "+tms34020" : "-tms34020"))
      continue;
    Diags.Report(diag::err_invalid_feature_combination)
        << ("unsupported TMS340 code generation feature '" + Feature + "'")
               .str();
    return false;
  }
  return true;
}
