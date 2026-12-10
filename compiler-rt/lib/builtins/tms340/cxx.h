// Part of the LLVM Project, under the Apache License v2.0 with LLVM Exceptions.
// See https://llvm.org/LICENSE.txt for license information.
// SPDX-License-Identifier: Apache-2.0 WITH LLVM-exception

#ifndef TMS340_CXX_H
#define TMS340_CXX_H

#ifdef __cplusplus
extern "C" {
#endif

/* Call once after C data initialization and before entering the application. */
void tms340_cxx_init(void);
/* Call at orderly shutdown, after the application returns. */
void tms340_cxx_fini(void);

#ifdef __cplusplus
}
#endif

#endif
