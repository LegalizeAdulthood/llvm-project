//===-- TMS340LTO.h - TMS340 LTO validation --------------------*- C++ -*-===//
//
// Part of the LLVM Project, under the Apache License v2.0 with LLVM Exceptions.
// See https://llvm.org/LICENSE.txt for license information.
// SPDX-License-Identifier: Apache-2.0 WITH LLVM-exception
//
//===----------------------------------------------------------------------===//

#ifndef LLVM_LIB_LTO_TMS340LTO_H
#define LLVM_LIB_LTO_TMS340LTO_H

#include "llvm/Support/Error.h"

namespace llvm {
class Module;
class Triple;

namespace lto {

bool hasTMS340LTOTripleMismatch(const Triple &Combined, const Triple &Input);
Expected<StringRef> getTMS340LTOCPU(const Module &M, StringRef RequestedCPU);

} // namespace lto
} // namespace llvm

#endif
