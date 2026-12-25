#define FLAG_IMPLEMENTATION
#include "flag.h"
#include <stdio.h>

int main(int argc, char **argv)
{
  const char *prog = flag_shift(&argc, &argv);

  Flag f;
  flag_begin(&f);
  while (flag_next(&f, &argc, &argv)) {
    const char *c = f.current;
    if (f.err != FLAG_NO_ERROR) {
      fprintf(stderr, "ERROR: %s: %s", c, flag_strerror(f.err));
      return 1;
    }
    if (f.positional) printf("positional = %s\n", c);
  }
  flag_end(&f);
}
