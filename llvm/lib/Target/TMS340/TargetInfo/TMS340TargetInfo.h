//===-- TMS340TargetInfo.h - Target registration---------------------------===//
//------------------------------------------------===//
//
//
// Part of the LLVM Project, under the Apache License v2.0 with LLVM Exceptions.
// See https://llvm.org/LICENSE.txt for license information.
// SPDX-License-Identifier: Apache-2.0 WITH LLVM-exception
//===----------------------------------------------------------------------===//

#ifndef LLVM_LIB_TARGET_TMS340_TARGETINFO_TMS340TARGETINFO_H
#define LLVM_LIB_TARGET_TMS340_TARGETINFO_TMS340TARGETINFO_H

namespace llvm {
class Target;
Target &getTheTMS340Target();
} // namespace llvm

#endif
