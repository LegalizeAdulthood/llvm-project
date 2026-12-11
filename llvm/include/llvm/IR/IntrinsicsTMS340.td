//===- IntrinsicsTMS340.td - TMS340 intrinsics --------------*- tablegen -*-===//
//
// Part of the LLVM Project, under the Apache License v2.0 with LLVM Exceptions.
// See https://llvm.org/LICENSE.txt for license information.
// SPDX-License-Identifier: Apache-2.0 WITH LLVM-exception
//
//===----------------------------------------------------------------------===//

let TargetPrefix = "tms340" in {
// The first argument is a native bit address. The configured pixel operation
// can read and write memory, including device memory.
def int_tms340_pixel_store : ClangBuiltin<"__builtin_tms340_put_pixel">,
    Intrinsic<[], [llvm_i32_ty, llvm_i32_ty], [IntrHasSideEffects]>;

// The address may refer to device memory and PSIZE can change between reads.
// Keep the access ordered even when its result is unused.
def int_tms340_pixel_load : ClangBuiltin<"__builtin_tms340_get_pixel">,
    Intrinsic<[llvm_i32_ty], [llvm_i32_ty], [IntrHasSideEffects]>;

// The source is read and the destination may be read and written.
def int_tms340_pixel_copy : ClangBuiltin<"__builtin_tms340_copy_pixel">,
    Intrinsic<[], [llvm_i32_ty, llvm_i32_ty], [IntrHasSideEffects]>;

// The rectangle extent is packed as height:width in DYDX order.
def int_tms340_pixel_fill : ClangBuiltin<"__builtin_tms340_fill_rect">,
    Intrinsic<[], [llvm_i32_ty, llvm_i32_ty, llvm_i32_ty, llvm_i32_ty],
              [IntrHasSideEffects]>;

// The rectangle extent is packed as height:width in DYDX order.
def int_tms340_pixel_blit : ClangBuiltin<"__builtin_tms340_blit_rect">,
    Intrinsic<[], [llvm_i32_ty, llvm_i32_ty, llvm_i32_ty, llvm_i32_ty,
                   llvm_i32_ty],
              [IntrHasSideEffects]>;

// Draw a line with graphics registers in hardware register order.
def int_tms340_pixel_line : ClangBuiltin<"__builtin_tms340_draw_line">,
    Intrinsic<[], [llvm_i32_ty, llvm_i32_ty, llvm_i32_ty, llvm_i32_ty,
                   llvm_i32_ty, llvm_i32_ty, llvm_i32_ty, llvm_i32_ty,
                   llvm_i32_ty, llvm_i32_ty, llvm_i32_ty, llvm_i32_ty,
                   llvm_i32_ty], [IntrHasSideEffects]>;

// Wait for posted graphics I/O stores before using or returning the state.
def int_tms340_graphics_sync : ClangBuiltin<"__builtin_tms340_graphics_sync">,
    Intrinsic<[], [], [IntrHasSideEffects]>;
}
