struct Row {
  unsigned before;
  unsigned value;
  unsigned after;
};

unsigned read_field(const struct Row *row);
unsigned read_previous(const unsigned *p);
unsigned read_far(const unsigned *p);
