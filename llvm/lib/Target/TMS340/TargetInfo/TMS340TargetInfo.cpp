//===-- TMS340TargetInfo.cpp - Target registration-------------------------===//
//------------------------------------------------===//
//
//
// Part of the LLVM Project, under the Apache License v2.0 with LLVM Exceptions.
// See https://llvm.org/LICENSE.txt for license information.
// SPDX-License-Identifier: Apache-2.0 WITH LLVM-exception
//===----------------------------------------------------------------------===//

#include "TargetInfo/TMS340TargetInfo.h"
#include "llvm/MC/TargetRegistry.h"

using namespace llvm;

static Target TheTMS340Target;

Target &llvm::getTheTMS340Target() { return TheTMS340Target; }

extern "C" LLVM_EXTERNAL_VISIBILITY void LLVMInitializeTMS340TargetInfo() {
  RegisterTarget<Triple::tms340> X(TheTMS340Target, "tms340", "TI TMS340",
                                   "TMS340");
}

// TMS340 currently provides MC components only.
extern "C" LLVM_EXTERNAL_VISIBILITY void LLVMInitializeTMS340Target() {}
