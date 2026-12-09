volatile int control;

int answer(void) {
  control = 0;
  if (control)
    __asm__ volatile(".space 524288"); // 32768 instruction words.
  return control + 42;
}
