#ifndef TMS340_TEST_TUNING_H
#define TMS340_TEST_TUNING_H

struct Row {
  unsigned before;
  unsigned value;
  unsigned after;
};

unsigned read_field(const struct Row *row);
unsigned read_previous(const unsigned *p);
unsigned read_far(const unsigned *p);
void write_field(struct Row *row, unsigned value);
void write_previous(unsigned *p, unsigned value);
void write_far(unsigned *p, unsigned value);
unsigned scan_words(const volatile unsigned *p, unsigned n,
                    const volatile unsigned **end);
unsigned count_reads(const volatile unsigned *port, unsigned n);
unsigned count_reads_near(const volatile unsigned *port, unsigned n);
unsigned count_reads_far(const volatile unsigned *port, unsigned n);
unsigned compare_score(int signed_value, unsigned unsigned_value);
void copy_words32(unsigned *out, const unsigned *in);
void copy_words128(unsigned *out, const unsigned *in);
void copy_bytes32(unsigned char *out, const unsigned char *in);

#endif
