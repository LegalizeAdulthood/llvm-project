#include "tally.h"

extern "C" {
volatile unsigned started = 1;
volatile unsigned destroyed;
}

Tally::Tally(unsigned char digit) : digit(digit), value(digit * 10u) {
  started = started * 10 + digit;
}

Tally::~Tally() { destroyed = destroyed * 10 + digit; }

unsigned Tally::add(Delta delta) {
  if (delta.digit != digit)
    return 0;
  value += delta.amount + delta.extra;
  return value;
}

Tally first(2);
