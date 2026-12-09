#ifndef TMS340_VARIADIC_H
#define TMS340_VARIADIC_H

unsigned checksum(int, unsigned, ...);
unsigned fixed_checksum(int, unsigned, int, int, const unsigned char *,
                        unsigned long, int);
int no_named(...);
int no_extras(unsigned, ...);
int no_args(...);

#endif
