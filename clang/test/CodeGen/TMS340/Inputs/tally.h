#ifndef TMS340_TEST_TALLY_H
#define TMS340_TEST_TALLY_H

struct Delta {
  unsigned char digit;
  unsigned amount;
  unsigned short extra;
};

static_assert(sizeof(Delta) == 7 && __builtin_offsetof(Delta, amount) == 1 &&
              __builtin_offsetof(Delta, extra) == 5);

class Tally {
  unsigned char digit;
  unsigned value;

public:
  explicit Tally(unsigned char digit);
  ~Tally();
  unsigned add(Delta delta);
};

static_assert(sizeof(Tally) == 5);

extern "C" {
extern volatile unsigned started, destroyed;
}
extern Tally first;

#endif
