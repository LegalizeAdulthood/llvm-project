#ifndef TMS340_RECORD_CALLS_H
#define TMS340_RECORD_CALLS_H

struct One {
  int value;
};

struct Pair {
  int x, y;
};

struct __attribute__((packed)) Packed {
  int value;
  unsigned short count;
  unsigned char tag;
};

typedef struct Pair (*PairFn)(struct Pair, int);

struct One update_one(int, struct One);
struct Pair update_pair(struct Pair, int);
struct Pair apply_pair(PairFn, struct Pair, int);
struct Packed update_packed(struct Packed);
struct Pair asm_pair(int, struct Pair, struct One);

#endif
