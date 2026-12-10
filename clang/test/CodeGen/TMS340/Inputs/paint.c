typedef __UINTPTR_TYPE__ bit_address;

#define CONTROL (*(volatile unsigned short *)(bit_address)0xc00000b0u)
#define PSIZE (*(volatile unsigned short *)(bit_address)0xc0000150u)
#define PMASKL (*(volatile unsigned short *)(bit_address)0xc0000160u)
#define PMASKH (*(volatile unsigned short *)(bit_address)0xc0000170u)

struct Frame {
  unsigned before;
  unsigned pixels;
  unsigned after;
};

volatile struct Frame frame;

unsigned fill(volatile unsigned *pixels, unsigned ink, unsigned count);

__attribute__((noinline)) int paint(unsigned ink) {
  frame.before = 0x11223344u;
  frame.pixels = 0x76543210u;
  frame.after = 0x89abcdefu;
  CONTROL = 0;
  PMASKL = 0;
#ifdef __TMS34020__
  PMASKH = 0;
#endif
  PSIZE = 4;

  unsigned drawn = fill(&frame.pixels, ink, 3);
  return drawn == ink && frame.before == 0x11223344u &&
                 frame.pixels == 0x76543dddu && frame.after == 0x89abcdefu
             ? 42
             : 0;
}

int answer(void) { return paint(0xd); }
