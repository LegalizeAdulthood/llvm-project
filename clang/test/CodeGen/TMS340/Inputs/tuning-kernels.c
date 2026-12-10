#include "tuning.h"

unsigned read_field(const struct Row *row) { return row->value; }
unsigned read_previous(const unsigned *p) { return p[-1]; }
unsigned read_far(const unsigned *p) { return p[1024]; }
