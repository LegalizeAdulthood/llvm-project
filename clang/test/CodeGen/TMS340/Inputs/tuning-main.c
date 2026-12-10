#include "tuning.h"

static struct Row records[64];
static unsigned far_words[1025];
static unsigned words[64];
static int loads(void) {
  unsigned sum = 0;
  for (unsigned i = 0; i != 64; ++i) {
    records[i].before = 3;
    records[i].value = i + 1;
  }
  for (unsigned i = 0; i != 64; ++i)
    sum += read_field(&records[i]);
  words[0] = 9;
  far_words[1024] = 11;
  return sum == 2080 && read_previous(words + 1) == 9 &&
         read_far(far_words) == 11;
}

#ifndef BENCH
#define BENCH 0
#endif
int answer(void) {
  if (BENCH == 28)
    return loads() ? 42 : 0;
  return loads() ? 42 : 0;
}
