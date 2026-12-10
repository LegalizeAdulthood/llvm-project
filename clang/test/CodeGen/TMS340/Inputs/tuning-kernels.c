#include "tuning.h"

unsigned read_field(const struct Row *row) { return row->value; }
unsigned read_previous(const unsigned *p) { return p[-1]; }
unsigned read_far(const unsigned *p) { return p[1024]; }

void write_field(struct Row *row, unsigned value) { row->value = value; }
void write_previous(unsigned *p, unsigned value) { p[-1] = value; }
void write_far(unsigned *p, unsigned value) { p[1024] = value; }

unsigned scan_words(const volatile unsigned *p, unsigned n,
                    const volatile unsigned **end) {
  unsigned sum = 0;
  while (n--)
    sum += *p++;
  *end = p;
  return sum;
}

unsigned count_reads(const volatile unsigned *port, unsigned n) {
  unsigned sum = 0;
  while (n--)
    sum += *port;
  return sum;
}

#define NOPS_4 "NOP\n\tNOP\n\tNOP\n\tNOP\n\t"
#define NOPS_8 NOPS_4 NOPS_4
#define NOPS_16 NOPS_8 NOPS_8
#define NOPS_24 NOPS_16 NOPS_8
#define NOP "NOP\n\t"

unsigned count_reads_near(const volatile unsigned *port, unsigned n) {
  unsigned sum = 0;
  while (n--) {
    sum += *port;
    __asm__ volatile(NOPS_24 NOP);
  }
  return sum;
}

unsigned count_reads_far(const volatile unsigned *port, unsigned n) {
  unsigned sum = 0;
  while (n--) {
    sum += *port;
    __asm__ volatile(NOPS_24 NOP NOP);
  }
  return sum;
}

unsigned compare_score(int signed_value, unsigned unsigned_value) {
  return (signed_value == 1) + 2 * (signed_value < 16) +
         4 * (unsigned_value < 32) + 8 * (unsigned_value == 0) +
         16 * (unsigned_value == 33);
}

void copy_words32(unsigned *out, const unsigned *in) {
  __builtin_memcpy(__builtin_assume_aligned(out, 4),
                   __builtin_assume_aligned(in, 4), 32);
}

void copy_words128(unsigned *out, const unsigned *in) {
  __builtin_memcpy(__builtin_assume_aligned(out, 4),
                   __builtin_assume_aligned(in, 4), 128);
}

void copy_bytes32(unsigned char *out, const unsigned char *in) {
  __builtin_memcpy(out, in, 32);
}
