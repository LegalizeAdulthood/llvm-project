unsigned answer(void) {
  volatile unsigned seed = 0x12345678;
  unsigned value = seed;
  for (unsigned i = 0; i != 47; ++i)
    value = (value << 3 | value >> 29) - 32;
  return value == 0x663c26dd ? 42 : 0;
}
