#include "variadic.h"
#include <stdarg.h>

extern int inspect_cursor(va_list);

__attribute__((noinline)) static unsigned consume_tail(va_list *args) {
  int promoted = va_arg(*args, int);
  const unsigned char *pointer = va_arg(*args, const unsigned char *);
  unsigned long word = va_arg(*args, unsigned long);
  int flag = va_arg(*args, int);
  return promoted + *pointer + (word & 255) + flag;
}

unsigned checksum(int bias, unsigned base, ...) {
  va_list first;
  va_start(first, base);
  int named = inspect_cursor(first);
  int signed_value = va_arg(first, int);
  int consumed = inspect_cursor(first);

  va_list second;
  va_copy(second, first);
  unsigned tail = consume_tail(&first);
  unsigned copied = consume_tail(&second);
  va_end(first);
  va_end(second);

  va_start(first, base);
  int restarted = va_arg(first, int);
  va_end(first);
  if (named != (int)base || consumed != signed_value ||
      restarted != signed_value || tail != copied)
    return 0;
  return bias + base + signed_value + tail;
}

unsigned fixed_checksum(int bias, unsigned base, int value, int promoted,
                        const unsigned char *pointer, unsigned long word,
                        int flag) {
  return bias + base + value + promoted + *pointer + (word & 255) + flag;
}

int no_named(...) {
  va_list args;
  va_start(args);
  int value = va_arg(args, int);
  va_end(args);
  return value;
}

int no_extras(unsigned base, ...) {
  va_list args;
  va_start(args, base);
  int value = inspect_cursor(args);
  va_end(args);
  return value;
}

int no_args(...) { return 7; }
