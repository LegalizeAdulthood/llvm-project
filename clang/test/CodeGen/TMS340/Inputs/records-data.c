#include "records.h"

volatile unsigned char payload[7] = {3, 4, 7, 9, 13, 17, 19};
volatile int counter = 1;

struct Board board = {
    2,
    {11, 13},
    {{4, 100, &payload[2], 17}, {5, 200, &payload[5], 23}},
    payload + 7,
    0,
};

int (*volatile updater)(int *, struct Item *) = update;
volatile unsigned char *volatile highptr = (volatile unsigned char *)0xf0000005u;

int update(int *address, struct Item *item) {
  int before = item->value;
  *address += 3;
  return item->value - before;
}
