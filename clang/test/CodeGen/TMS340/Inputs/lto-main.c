int scalar_answer(void);
int record_answer(void);
int loop_answer(void);
extern volatile int counter;
static volatile unsigned divisor_high = 1;
static volatile unsigned divisor_low = 7;

int answer(void) {
  const int scalar = scalar_answer();
  const int record = record_answer();
  const int loop = loop_answer();
  const unsigned long long divisor =
      (unsigned long long)divisor_high << 32 | divisor_low;
  const unsigned long long numerator = 42ULL * ((1ULL << 32) + 7);
  const int ok =
      scalar == 42 && record == 42 && loop == 42 && numerator / divisor == 42;
  counter = ok ? 42 : 0;
  return counter;
}
