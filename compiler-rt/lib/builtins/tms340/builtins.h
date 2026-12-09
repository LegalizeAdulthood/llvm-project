// Part of the LLVM Project, under the Apache License v2.0 with LLVM Exceptions.
// See https://llvm.org/LICENSE.txt for license information.
// SPDX-License-Identifier: Apache-2.0 WITH LLVM-exception

#ifndef TMS340_INTEGER_BUILTINS_H
#define TMS340_INTEGER_BUILTINS_H

#ifdef __cplusplus
extern "C" {
#endif

long long __muldi3(long long, long long);
long long __divdi3(long long, long long);
long long __moddi3(long long, long long);
unsigned long long __udivdi3(unsigned long long, unsigned long long);
unsigned long long __umoddi3(unsigned long long, unsigned long long);
unsigned long long __udivmoddi4(unsigned long long, unsigned long long,
                                unsigned long long *);
long long __ashldi3(long long, int);
long long __ashrdi3(long long, int);
long long __lshrdi3(long long, int);

#ifdef __cplusplus
}
#endif
#endif
