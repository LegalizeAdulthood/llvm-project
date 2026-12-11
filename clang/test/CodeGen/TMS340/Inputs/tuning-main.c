#include "tuning.h"

static struct Row records[64];
static unsigned far_words[1025];
static unsigned words[64];
static volatile unsigned port;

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

static int stores(void) {
  for (unsigned i = 0; i != 64; ++i) {
    records[i].before = 0x11223344;
    records[i].value = 0;
    records[i].after = 0x55667788;
    write_field(&records[i], i + 1);
  }
  for (unsigned i = 0; i != 64; ++i)
    if (records[i].before != 0x11223344 || records[i].value != i + 1 ||
        records[i].after != 0x55667788)
      return 0;
  write_previous(words + 1, 9);
  write_far(far_words, 11);
  return words[0] == 9 && far_words[1024] == 11;
}

static int stream(void) {
  for (unsigned i = 0; i != 64; ++i)
    words[i] = i + 1;
  const volatile unsigned *end;
  if (scan_words(words, 0, &end) != 0 || end != words)
    return 0;
  if (scan_words(words, 1, &end) != 1 || end != words + 1)
    return 0;
  return scan_words(words, 64, &end) == 2080 && end == words + 64;
}

static int loops(void) {
  port = 7;
  return count_reads(&port, 0) == 0 && count_reads(&port, 1) == 7 &&
         count_reads(&port, 64) == 448 &&
         count_reads_near(&port, 64) == 448 &&
         count_reads_far(&port, 64) == 448;
}

static int compares(void) {
  unsigned total = 0;
  for (unsigned i = 0; i != 64; ++i)
    total += compare_score((int)i - 16, i);
  return total == 217 && compare_score(-2147483647 - 1, ~0u) == 2 &&
         compare_score(2147483647, 32) == 0;
}

static _Alignas(4) unsigned input[34];
static _Alignas(4) unsigned output[34];

static int copies(unsigned n) {
  for (unsigned i = 0; i != 34; ++i) {
    input[i] = 0x10203040u + i * 0x01010101u;
    output[i] = 0xabcdef01u;
  }
  if (n == 8) {
    copy_words32(output + 1, input + 1);
  } else {
    unsigned saved_b0, saved_b2, saved_b7;
    // These fixed B-file registers are reserved from general allocation.
    __asm__ volatile("MOVE B0,%0\n\tMOVE B2,%1\n\tMOVE B7,%2\n\t"
                     "MOVK 7,B0\n\tMOVK 11,B2\n\tMOVK 13,B7"
                     : "=r"(saved_b0), "=r"(saved_b2), "=r"(saved_b7)
                     :
                     : "memory");
    copy_words128(output + 1, input + 1);
    unsigned b0, b2, b7;
    __asm__ volatile("MOVE B0,%0\n\tMOVE B2,%1\n\tMOVE B7,%2\n\t"
                     "MOVE %3,B0\n\tMOVE %4,B2\n\tMOVE %5,B7"
                     : "=&r"(b0), "=&r"(b2), "=&r"(b7)
                     : "r"(saved_b0), "r"(saved_b2), "r"(saved_b7)
                     : "memory");
    if (b0 != 7 || b2 != 11 || b7 != 13)
      return 0;
  }
  for (unsigned i = 0; i != 34; ++i) {
    unsigned expected = i > 0 && i <= n ? input[i] : 0xabcdef01u;
    if (output[i] != expected)
      return 0;
  }
  unsigned char *dst = (unsigned char *)output;
  const unsigned char *src = (const unsigned char *)input;
  unsigned char before = dst[0], after = dst[33];
  copy_bytes32(dst + 1, src + 1);
  for (unsigned i = 1; i != 33; ++i)
    if (dst[i] != src[i])
      return 0;
  return dst[0] == before && dst[33] == after;
}

#ifndef BENCH
#define BENCH 0
#endif
int answer(void) {
  if (BENCH == 28)
    return loads() ? 42 : 0;
  if (BENCH == 29)
    return stores() ? 42 : 0;
  if (BENCH == 30)
    return stream() ? 42 : 0;
  if (BENCH == 32)
    return loops() ? 42 : 0;
  if (BENCH == 34)
    return compares() ? 42 : 0;
  if (BENCH == 35)
    return copies(8) ? 42 : 0;
  if (BENCH == 36)
    return copies(32) ? 42 : 0;
  return loads() && stores() && stream() && loops() && compares() &&
                 copies(8) && copies(32)
             ? 42
             : 0;
}
