#include "tally.h"
#include <tms340/cxx.h>

Tally second(3);

static unsigned cached_value() {
  static Tally cached(5);
  return cached.add({5, 0, 0});
}

extern "C" int answer() {
  if (started != 123 || destroyed != 0)
    return 0;
  {
    Tally local(4);
    if (local.add({4, 1, 1}) != 42)
      return 0;
  }
  if (destroyed != 4 || cached_value() != 50 || cached_value() != 50 ||
      started != 12345 || first.add({2, 7, 3}) != 30)
    return 0;
  return second.add({3, 9, 3});
}
