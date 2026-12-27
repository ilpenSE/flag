#define FLAG_IMPLEMENTATION
#include "flag.h"
#include <stdio.h>

int main(int argc, char **argv)
{
  const char *prog = flag_shift(&argc, &argv);
  (void)prog;

  Flag f;
  FlagSpec tbl[256] = {0};
  flag_begin(&f, tbl, sizeof(tbl)/sizeof(*tbl));

  bool help = false; flag_boolean(&f, &help, "--help", "Print help", "-h");

  bool foo_set = false;
  FlagString foo_val = {0};
  flag_toggle(&f, (FlagToggle){.set=&foo_set, .kind=FLAG_STR, .as.string=&foo_val}, "foo", "foo desc", "for");

  while (flag_next(&f, &argc, &argv)) {
    const char *c = f.current.data;
    if (f.err != FLAG_NO_ERROR) {
      fprintf(stderr, "ERROR: %s: %s\n", c, flag_strerror(f.err));
      return 1;
    }
    if (f.positional) printf("positional = %s\n", c);
  }
  flag_end(&f);

  if (help) {
    printf("help!!!\n");
  }

  if (foo_set) {
    if (foo_val.data) {
      printf("foo set: %.*s!\n", (int)foo_val.count, foo_val.data);
    } else printf("foo set without a value\n");
  } else printf("foo not set!\n");
}
