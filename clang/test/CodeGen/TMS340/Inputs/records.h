#ifndef TMS340_TEST_RECORDS_H
#define TMS340_TEST_RECORDS_H

struct Item {
  unsigned char tag;
  int value;
  volatile unsigned char *data;
  unsigned short timer;
};

struct Board {
  unsigned char id;
  unsigned char prefix[2];
  struct Item items[2];
  volatile unsigned char *end;
  volatile unsigned char *nil;
};

extern struct Board board;
extern volatile unsigned char payload[7];
extern volatile int counter;
int update(int *address, struct Item *item);
extern int (*volatile updater)(int *, struct Item *);
extern volatile unsigned char *volatile highptr;
int probe_record(void);

#endif
