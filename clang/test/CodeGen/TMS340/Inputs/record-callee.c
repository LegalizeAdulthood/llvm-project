#include "record-calls.h"

volatile int pair_calls = 1;

struct One update_one(int delta, struct One one) {
  one.value += delta;
  return one;
}

struct Pair update_pair(struct Pair pair, int delta) {
  ++pair_calls;
  pair.x += delta;
  pair.y -= delta;
  return pair;
}

struct Pair apply_pair(PairFn callback, struct Pair pair, int delta) {
  return callback(pair, delta);
}

struct Packed update_packed(struct Packed packed) {
  ++packed.value;
  packed.count += 6;
  packed.tag += 3;
  return packed;
}
