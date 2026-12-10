typedef __UINTPTR_TYPE__ bit_address;

#define CONTROL (*(volatile unsigned short *)(bit_address)0xc00000b0u)
#define PSIZE (*(volatile unsigned short *)(bit_address)0xc0000150u)
#define PMASKL (*(volatile unsigned short *)(bit_address)0xc0000160u)
#define PMASKH (*(volatile unsigned short *)(bit_address)0xc0000170u)

extern "C" unsigned fill(volatile unsigned *pixels, unsigned ink,
                         unsigned count);

class Canvas {
public:
  unsigned before;
  volatile unsigned pixels;
  unsigned after;
  unsigned char ink;
  static unsigned capacity;

  unsigned draw();
};

unsigned Canvas::draw() {
  unsigned drawn = fill(&pixels, ink, 3);
  return drawn;
}

extern "C" int answer() {
  Canvas canvas;
  canvas.before = 0x11223344u;
  canvas.pixels = 0x76543210u;
  canvas.after = 0x89abcdefu;
  canvas.ink = 0xd;

  CONTROL = 0;
  PMASKL = 0;
#ifdef __TMS34020__
  PMASKH = 0;
#endif
  PSIZE = 4;

  return canvas.draw() == canvas.ink && canvas.before == 0x11223344u &&
                 canvas.pixels == 0x76543dddu && canvas.after == 0x89abcdefu
             ? 42
             : 0;
}
