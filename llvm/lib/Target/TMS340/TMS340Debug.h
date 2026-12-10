//===-- TMS340Debug.h - TI COFF debug output --------------------*- C++ -*-===//
//
// Part of the LLVM Project, under the Apache License v2.0 with LLVM Exceptions.
// See https://llvm.org/LICENSE.txt for license information.
// SPDX-License-Identifier: Apache-2.0 WITH LLVM-exception
//
//===----------------------------------------------------------------------===//

#ifndef LLVM_LIB_TARGET_TMS340_TMS340DEBUG_H
#define LLVM_LIB_TARGET_TMS340_TMS340DEBUG_H

#include <memory>

namespace llvm {
class AsmPrinter;
class AsmPrinterHandler;
std::unique_ptr<AsmPrinterHandler> createTMS340DebugHandler(AsmPrinter &AP);
} // namespace llvm

#endif
