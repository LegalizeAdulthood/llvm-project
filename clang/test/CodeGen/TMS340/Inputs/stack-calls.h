#ifndef TMS340_TEST_STACK_CALLS_H
#define TMS340_TEST_STACK_CALLS_H

typedef int (*callback_t)(signed char, unsigned short,
                          int, int, int, int, int, int, int, int, int, int,
                          int, int, int, int, int, int, int, int, int, int);
typedef int (*zero_callback_t)(void);

int recurse(int depth, callback_t callback);
int bounce(int depth, callback_t callback, volatile unsigned char *frame);
int invoke_zero(zero_callback_t callback);
int many_args(signed char, unsigned short,
              int, int, int, int, int, int, int, int, int, int,
              int, int, int, int, int, int, int, int, int, int);
int no_args(void);

#endif
