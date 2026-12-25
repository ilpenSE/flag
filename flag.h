// !!! NOT COMPLETED !!!
// C version of flag.hpp
#ifndef FLAG_H
#define FLAG_H

#include <stdbool.h>
#include <string.h>

#ifdef __cplusplus
#define FLAGDEF extern "C"
#else
#define FLAGDEF extern
#endif

static inline const char *flag_shift(int *argc, char ***argv)
{ return *argc == 0 ? NULL : ((*argc)--, *(*argv)++); }

typedef enum {
  FLAG_NO_ERROR = 0,
  FLAG_INVALID_VALUE,
  FLAG_VALUE_REQUIRED,
} FlagError;

FLAGDEF const char *flag_strerror(FlagError e);

typedef struct {
  const char *current;
  bool positional;
  FlagError err;

  // private fields
  bool flags_done;
} Flag;

FLAGDEF void flag_begin(Flag *flag);
FLAGDEF void flag_end(Flag *flag);
FLAGDEF bool flag_next(Flag *p, int *argc, char ***argv);

#ifdef FLAG_IMPLEMENTATION

FLAGDEF const char *flag_strerror(FlagError e)
{
  switch (e) {
  case FLAG_NO_ERROR: return "<no error>";
  case FLAG_INVALID_VALUE: return "invalid value";
  case FLAG_VALUE_REQUIRED: return "value required";
  }
  return "<unknown>";
}

FLAGDEF void flag_begin(Flag *flag)
{
  flag->current = NULL;
  flag->positional = false;
  flag->flags_done = false;
  flag->err = FLAG_NO_ERROR;
}

FLAGDEF void flag_end(Flag *flag)
{
}

FLAGDEF bool flag_next(Flag *p, int *argc, char ***argv)
{
  p->err = FLAG_NO_ERROR;
  p->positional = false;

  const char *arg = flag_shift(argc, argv);
  if (!arg) return false;

  if (!p->flags_done && strcmp(arg, "--") == 0) {
    p->flags_done = true;
    return flag_next(p, argc, argv);
  }

  p->current = arg;

  // args without prefix '-' or everything after '-' is positional
  if (p->flags_done || strcmp(arg, "-") == 0 || *arg != '-') {
    p->positional = true;
    return true;
  }

  return true;
}

#endif // FLAG_IMPLEMENTATION

#endif // FLAG_H
