#include "stack-calls.h"

static volatile int values[20] = {
    1, 2, 3, 4, 5, 6, 7, 8, 9, 10,
    11, 12, 13, 14, 15, 16, 17, 18, 19, 20,
};

int recurse(int depth, callback_t callback) {
  volatile unsigned char large[5000];
  volatile int tail = 20 + depth;
  large[0] = depth + 1;
  large[4999] = depth + 2;

  int a = values[0], b = values[1], c = values[2], d = values[3];
  int e = values[4], f = values[5], g = values[6], h = values[7];
  int i = values[8], j = values[9], k = values[10], l = values[11];
  int m = values[12], n = values[13], o = values[14], p = values[15];
  int q = values[16], r = values[17], s = values[18], t = values[19];

  int child = depth ? bounce(depth, callback, large) : 5;
  int probe = callback(-2, 65520, a, b, c, d, e, f, g, h, i, j,
                       k, l, m, n, o, p, q, r, s, t);
  return child + probe + large[0] + large[4999] + tail + depth;
}

int invoke_zero(zero_callback_t callback) {
  return callback();
}
