/* Compile with TI GSPCL 5.01 in both -v10 and -v20 modes. */
#include "stdarg.h"

struct record {
  signed char tag;
  unsigned lo : 3;
  unsigned hi : 10;
  short sample;
};

union overlay {
  char first;
  short word;
  struct record record;
};

char anchor;
short half;
int word;
struct record records[2];
union overlay overlay;
struct record *second = &records[1];
unsigned record_size = sizeof(struct record);
long null_bits = (long)(void *)0;

int combine(signed char delta, struct record *record) {
  return -record->tag + record->lo + record->hi + record->sample - delta;
}

int call_combine(signed char delta) {
  return combine(delta, &records[1]);
}

struct record make(struct record input) {
  return input;
}

void call_make(void) {
  records[0] = make(records[1]);
}

int variadic(int first, ...) {
  va_list rest;
  int next;
  va_start(rest, first);
  next = va_arg(rest, int);
  va_end(rest);
  return first - next;
}

float echo_float(float value) {
  return value;
}

float call_float(void) {
  return echo_float(2.0F);
}
