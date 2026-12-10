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
