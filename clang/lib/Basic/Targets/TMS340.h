//===--- TMS340.h - TMS340 Target Info --------------------------*- C++ -*-===//
//
// Part of the LLVM Project, under the Apache License v2.0 with LLVM Exceptions.
// See https://llvm.org/LICENSE.txt for license information.
// SPDX-License-Identifier: Apache-2.0 WITH LLVM-exception
//
//===----------------------------------------------------------------------===//

#ifndef LLVM_CLANG_LIB_BASIC_TARGETS_TMS340_H
#define LLVM_CLANG_LIB_BASIC_TARGETS_TMS340_H

#include "clang/Basic/TargetInfo.h"

namespace clang::targets {

class LLVM_LIBRARY_VISIBILITY TMS340TargetInfo : public TargetInfo {
  bool IsTMS34020 = false;

public:
  TMS340TargetInfo(const llvm::Triple &Triple, const TargetOptions &);

  void getTargetDefines(const LangOptions &Opts,
                        MacroBuilder &Builder) const override;

  bool isValidCPUName(StringRef Name) const override {
    return Name == "tms34010" || Name == "tms34020";
  }
  bool setCPU(StringRef Name) override;
  void fillValidCPUList(SmallVectorImpl<StringRef> &Values) const override;
  bool hasFeature(StringRef Feature) const override;
  unsigned getMinGlobalAlign(uint64_t Size, bool HasNonWeakDef) const override;
  bool allowsLargerPreferedTypeAlignment() const override { return false; }
  bool handleTargetFeatures(std::vector<std::string> &Features,
                            DiagnosticsEngine &Diags) override;

  llvm::SmallVector<Builtin::InfosShard> getTargetBuiltins() const override;
  bool validateLocalRegisterVariable(StringRef RegName) const override;
  bool validateGlobalRegisterVariable(StringRef, unsigned,
                                      bool &HasSizeMismatch) const override;
  bool validateAsmConstraint(const char *&Name,
                             ConstraintInfo &Info) const override;
  bool validateInputSize(const llvm::StringMap<bool> &FeatureMap,
                         StringRef Constraint, unsigned Size) const override;
  bool validateOutputSize(const llvm::StringMap<bool> &FeatureMap,
                          StringRef Constraint, unsigned Size) const override;
  std::string_view getClobbers() const override { return "~{st},~{f0}"; }
  BuiltinVaListKind getBuiltinVaListKind() const override {
    return CharPtrBuiltinVaList;
  }

protected:
  ArrayRef<const char *> getGCCRegNames() const override;
  ArrayRef<GCCRegAlias> getGCCRegAliases() const override;
};

} // namespace clang::targets

#endif
