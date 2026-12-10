// Part of the LLVM Project, under the Apache License v2.0 with LLVM Exceptions.
// See https://llvm.org/LICENSE.txt for license information.
// SPDX-License-Identifier: Apache-2.0 WITH LLVM-exception

#include "cxx.h"

typedef __UINTPTR_TYPE__ bit_address;
typedef void (*Initializer)(void);

extern const bit_address tms340_pinit_begin[];
extern const bit_address tms340_pinit_end[];

unsigned char __dso_handle;

enum { DestructorCapacity = 32 };
struct Destructor {
  void (*function)(void *);
  void *object;
};

static struct Destructor destructors[DestructorCapacity];
static unsigned destructor_count;

void tms340_cxx_init(void) {
  bit_address start = (bit_address)tms340_pinit_begin;
  bit_address end = (bit_address)tms340_pinit_end;
  for (bit_address entry = start; entry < end; entry += 32) {
    Initializer init = (Initializer) * (const bit_address *)entry;
    init();
  }
}

int __cxa_atexit(void (*function)(void *), void *object, void *dso) {
  if (dso != &__dso_handle || destructor_count == DestructorCapacity)
    return -1;
  destructors[destructor_count].function = function;
  destructors[destructor_count].object = object;
  ++destructor_count;
  return 0;
}

void __cxa_finalize(void *dso) {
  if (dso && dso != &__dso_handle)
    return;
  while (destructor_count) {
    struct Destructor *entry = &destructors[--destructor_count];
    entry->function(entry->object);
  }
}

void tms340_cxx_fini(void) { __cxa_finalize(&__dso_handle); }
