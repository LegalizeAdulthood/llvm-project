//===--- TMS340Address.h - TMS340 pointer representation --------*- C++ -*-===//
//
// Part of the LLVM Project, under the Apache License v2.0 with LLVM Exceptions.
// See https://llvm.org/LICENSE.txt for license information.
// SPDX-License-Identifier: Apache-2.0 WITH LLVM-exception
//
//===----------------------------------------------------------------------===//

#ifndef LLVM_CLANG_LIB_CODEGEN_TMS340ADDRESS_H
#define LLVM_CLANG_LIB_CODEGEN_TMS340ADDRESS_H

#include "CGBuilder.h"
#include "llvm/IR/Intrinsics.h"

namespace clang::CodeGen {

llvm::CallInst *emitTMS340NativeBitAccess(CGBuilderTy &Builder,
                                          llvm::Value *Addr, unsigned Width,
                                          llvm::Value *WriteValue = nullptr);

inline llvm::Value *emitTMS340NativePointer(CGBuilderTy &Builder,
                                            llvm::Value *Pointer) {
  auto *I32 = Builder.getInt32Ty();
  auto *Bits = Builder.CreatePtrToInt(Pointer, I32);
  return Builder.CreateIntrinsic(llvm::Intrinsic::fshl, {I32},
                                 {Bits, Bits, Builder.getInt32(3)});
}

inline llvm::Value *emitTMS340BytePointer(CGBuilderTy &Builder,
                                          llvm::Value *Native,
                                          llvm::Type *PtrTy) {
  auto *Bytes =
      Builder.CreateIntrinsic(llvm::Intrinsic::fshr, {Builder.getInt32Ty()},
                              {Native, Native, Builder.getInt32(3)});
  return Builder.CreateIntToPtr(Bytes, PtrTy);
}

} // namespace clang::CodeGen

#endif
