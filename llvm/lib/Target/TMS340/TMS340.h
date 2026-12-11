//===- TMS340.h - TMS340 code generation passes -----------------*- C++ -*-===//
//
// Part of the LLVM Project, under the Apache License v2.0 with LLVM Exceptions.
// See https://llvm.org/LICENSE.txt for license information.
// SPDX-License-Identifier: Apache-2.0 WITH LLVM-exception
//
//===----------------------------------------------------------------------===//

#ifndef LLVM_LIB_TARGET_TMS340_TMS340_H
#define LLVM_LIB_TARGET_TMS340_TMS340_H

namespace llvm {
class PassRegistry;

void initializeTMS340AsmPrinterPass(PassRegistry &);
void initializeTMS340CountedBranchPass(PassRegistry &);
void initializeTMS340InlineAddPass(PassRegistry &);
void initializeTMS340ISelLegacyPass(PassRegistry &);
} // namespace llvm

#endif
