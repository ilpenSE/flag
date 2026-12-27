// !!! NOT COMPLETED !!!
// C version of flag.hpp
#ifndef FLAG_H
#define FLAG_H

#include <stdbool.h>
#include <stddef.h>

#ifdef __cplusplus
#define FLAGDEF extern "C"
#else
#define FLAGDEF extern
#endif

// You can change them:
#define FLAG_TOGGLE_PREFIX_ "-f"
#define FLAG_TOGGLE_NO_PREFIX_ "-fno-"

// Basically a string view
typedef struct FlagString {
  const char *data;
  size_t count;
} FlagString;

typedef struct FlagToggle FlagToggle;

#define FLAG_KINDS \
  X(FLAG_BOOL, bool *, boolean) \
  X(FLAG_STR, FlagString *, string) \
  X(FLAG_INT, int *, integer) \
  X(FLAG_TOGGLE, FlagToggle, toggle) \

typedef enum {
  FLAG_NONE,
#define X(E, _1, _2) E,
FLAG_KINDS
#undef X
} FlagKind;

struct FlagToggle {
  bool *set;
  FlagKind kind;
  union {
    FlagString *string;
    int *integer;
  } as;
};

typedef struct {
  FlagKind kind;
  union {
#define X(_1, T, Name) T Name;
FLAG_KINDS
#undef X
  } as;
} FlagBind;

typedef struct FlagSpec {
  FlagString name, desc, alias;
  FlagBind bind;
} FlagSpec;

static inline const char *flag_shift(int *argc, char ***argv)
{ return *argc == 0 ? NULL : ((*argc)--, *(*argv)++); }

typedef enum {
  FLAG_NO_ERROR = 0,
  FLAG_INVALID_VALUE,
  FLAG_UNRECOGNIZED_OPTION,
  FLAG_VALUE_REQUIRED,
} FlagError;

FLAGDEF const char *flag_strerror(FlagError e);

typedef struct {
  FlagString current;
  bool positional;
  FlagError err;

  // private fields
  bool flags_done;
  FlagSpec *specs;
  size_t specs_count;
  size_t specs_capacity;
} Flag;

FLAGDEF void flag_begin(Flag *flag, FlagSpec *specs, size_t specs_count);
FLAGDEF void flag_end(Flag *flag);

#define X(E, T, FName)                                                                                \
FLAGDEF void flag_##FName(Flag *flag, T bind, const char *name, const char *desc, const char *alias); \

FLAG_KINDS
#undef X

FLAGDEF bool flag_next(Flag *p, int *argc, char ***argv);

// String functions
FLAGDEF FlagString flag_string_from_cstr(const char *cstr);
FLAGDEF bool flag_string_eq(FlagString lhs, FlagString rhs);
FLAGDEF bool flag_string_eq_cstr(FlagString lhs, const char *rhs);
FLAGDEF FlagString flag_string_chop_by_delim(FlagString *str, char delim);
FLAGDEF FlagString flag_string_chop_left(FlagString *self, size_t n);
FLAGDEF bool flag_string_starts_with(FlagString str, FlagString prefix);
FLAGDEF bool flag_string_empty(FlagString str);

#ifdef FLAG_IMPLEMENTATION

#include <string.h>
#include <stdlib.h>

typedef struct {
  const FlagSpec *spec;
  size_t sp_idx;
} FlagFindResult;

typedef struct {
  FlagString prefix, body;
} FlagSpelling;

typedef struct { FlagSpelling s[4]; } FlagSpellings;

// Static function forward declerations
static char flag_spelling_at(const FlagSpelling *self, size_t i);
static FlagSpellings flag_spellings_(const FlagSpec *s);
static bool flag_spelling_eq_(const FlagSpelling *lhs, const FlagSpelling *rhs);
static FlagFindResult flag_find_spec_(Flag *p, FlagString arg);
static FlagSpelling flag_make_spelling_(FlagString str);

static size_t flag_npos_ = -1;

static FlagString flag_toggle_prefixes_[] = {
  {.data=FLAG_TOGGLE_PREFIX_, .count=sizeof(FLAG_TOGGLE_PREFIX_)-1},
  {.data=FLAG_TOGGLE_NO_PREFIX_, .count=sizeof(FLAG_TOGGLE_NO_PREFIX_)-1},
};

FLAGDEF const char *flag_strerror(FlagError e)
{
  switch (e) {
  case FLAG_NO_ERROR: return "<no error>";
  case FLAG_UNRECOGNIZED_OPTION: return "unrecognized option";
  case FLAG_INVALID_VALUE: return "invalid value";
  case FLAG_VALUE_REQUIRED: return "value required";
  }
  return "<unknown>";
}

FLAGDEF void flag_begin(Flag *flag, FlagSpec *specs, size_t specs_capacity)
{
  *flag = (Flag){0};
  flag->specs = specs;
  flag->specs_capacity = specs_capacity;
}

FLAGDEF void flag_end(Flag *flag)
{
  (void)flag;
}

FLAGDEF bool flag_next(Flag *p, int *argc, char ***argv)
{
  p->err = FLAG_NO_ERROR;
  p->positional = false;

  const char *argp = flag_shift(argc, argv);
  if (!argp) return false;
  FlagString arg = flag_string_from_cstr(argp);

  if (!p->flags_done && flag_string_eq_cstr(arg, "--")) {
    p->flags_done = true;
    return flag_next(p, argc, argv);
  }

  p->current = arg;

  // args without prefix '-' or everything after '-' is positional
  if (p->flags_done || flag_string_eq_cstr(arg, "-") || *arg.data != '-') {
    p->positional = true;
    return true;
  }

  bool has_inline = false;
  FlagString inline_val;

  FlagString chopped = flag_string_chop_by_delim(&arg, '=');
  if (arg.data) has_inline = true;
  inline_val = arg;
  arg = chopped;
  p->current = arg;

  FlagFindResult r = flag_find_spec_(p, arg);
  const FlagSpec *found = r.spec;
  size_t sp_idx = r.sp_idx;
  if (!found) {
    p->err = FLAG_UNRECOGNIZED_OPTION;
    return true;
  }

  FlagBind bind = found->bind;

  bool takes_value = false;
  bool value_required = true;
  if (bind.kind == FLAG_TOGGLE) {
    *bind.as.toggle.set = sp_idx % 2 == 0; // even: -f, odd: -fno-
    takes_value = bind.as.toggle.kind != FLAG_NONE;
    value_required = false;
  } else takes_value = bind.kind != FLAG_BOOL;

  FlagString value = {0};
  if (takes_value) {
    if (has_inline) {
      value = inline_val;
    } else {
      const char *valp = flag_shift(argc, argv);
      if (!valp && value_required) {
        p->err = FLAG_VALUE_REQUIRED;
        return true;
      }
      if (valp) value = flag_string_from_cstr(valp);
    }
  }

  if (!takes_value && has_inline) {
    p->err = FLAG_INVALID_VALUE;
    return true;
  }

again:
  switch (bind.kind) {
  case FLAG_BOOL: *bind.as.boolean = true; break;
  case FLAG_STR: {
    if (value.data) *bind.as.string = value;
  } break;
  case FLAG_INT: {
    if (!value.data) break;
    char *end;
    long result = strtol(value.data, &end, 10);
    if (value.data != end) {
      p->err = FLAG_INVALID_VALUE;
      return true;
    }
    *bind.as.integer = (int)result;
  } break;
  case FLAG_TOGGLE: {
    FlagToggle t = bind.as.toggle;
    bind = (FlagBind){.kind=t.kind};
    if (t.kind == FLAG_STR) bind.as.string = t.as.string;
    else bind.as.integer = t.as.integer;
    goto again;
  }
  case FLAG_NONE: break;
  }

  return true;
}

static FlagFindResult flag_find_spec_(Flag *p, FlagString arg)
{
  for (size_t i = 0; i < p->specs_count; i++) {
    FlagSpec *s = &p->specs[i];
    FlagSpellings forms_ = flag_spellings_(s);
    FlagSpelling *forms = forms_.s;

    for (size_t j = 0; j < 4; j++) {
      if (flag_string_empty(forms[j].body)) continue;
      FlagSpelling arg_spelling = flag_make_spelling_(arg);
      if (flag_spelling_eq_(&arg_spelling, &forms[j])) return (FlagFindResult){s, j};
    }
  }
  return (FlagFindResult){NULL, 0};
}

static char flag_spelling_at(const FlagSpelling *self, size_t i)
{ return i < self->prefix.count ? self->prefix.data[i] : self->body.data[i - self->prefix.count]; }

static bool flag_spelling_eq_(const FlagSpelling *lhs, const FlagSpelling *rhs)
{
  size_t lhs_sz = lhs->body.count + lhs->prefix.count;
  size_t rhs_sz = rhs->body.count + rhs->prefix.count;
  if (lhs_sz != rhs_sz) return false;
  for (size_t i = 0; i < lhs_sz; i++) {
    if (flag_spelling_at(lhs, i) != flag_spelling_at(rhs, i)) return false;
  }
  return true;
}

static FlagSpellings flag_spellings_(const FlagSpec *s)
{
  FlagString name = s->name, alias = s->alias;

  if (s->bind.kind != FLAG_TOGGLE) {
    return (FlagSpellings){.s={
      {.body=name}, {.body=alias}
    }};
  }
  return (FlagSpellings){.s={
    {.prefix=flag_toggle_prefixes_[0], .body=name},  {.prefix=flag_toggle_prefixes_[1], .body=name},
    {.prefix=flag_toggle_prefixes_[0], .body=alias}, {.prefix=flag_toggle_prefixes_[1], .body=alias}
  }};
}

FLAGDEF bool flag_string_starts_with(FlagString str, FlagString prefix)
{
  if (str.count < prefix.count) return false;
  return memcmp(str.data, prefix.data, prefix.count) == 0;
}

FLAGDEF bool flag_string_empty(FlagString str)
{ return !str.data || !(*str.data); }

FLAGDEF FlagString flag_string_chop_left(FlagString *self, size_t n)
{
  if (self->count < n) return (FlagString){0};
  FlagString r = {.data=self->data, .count=n};
  self->data += n;
  self->count -= n;
  return r;
}

static FlagSpelling flag_make_spelling_(FlagString str)
{
  for (size_t i = 0; i < 2; i++) {
    FlagString pp = flag_toggle_prefixes_[i];
    if (flag_string_starts_with(str, pp)) {
      flag_string_chop_left(&str, pp.count);
      return (FlagSpelling){.prefix=pp, .body=str};
    }
  }

  return (FlagSpelling){.body=str};
}

FLAGDEF FlagString flag_string_from_cstr(const char *cstr)
{ return (FlagString){.data=cstr, .count=strlen(cstr)}; }

FLAGDEF bool flag_string_eq(FlagString lhs, FlagString rhs)
{
  if (lhs.count != rhs.count) return false;
  return memcmp(lhs.data, rhs.data, lhs.count) == 0;
}

FLAGDEF bool flag_string_eq_cstr(FlagString lhs, const char *rhs)
{ return flag_string_eq(lhs, flag_string_from_cstr(rhs)); }

FLAGDEF FlagString flag_string_chop_by_delim(FlagString *self, char delim)
{
  const char *found = (const char *)memchr(self->data, delim, self->count);
  if (!found) {
    FlagString result = *self;
    self->data = NULL;
    self->count = 0;
    return result;
  }

  size_t n = found - self->data;
  FlagString result = {.data=self->data, .count=n};

  self->count -= n + 1;
  if (self->count == 0) self->data = NULL;
  else self->data = found + 1;
  return result;
}

#define X(E, T, FName)                                                                               \
FLAGDEF void flag_##FName(Flag *flag, T bind, const char *name, const char *desc, const char *alias) \
{                                                                                                    \
  if (flag->specs_count >= flag->specs_capacity) return;                                             \
  flag->specs[flag->specs_count++] = (FlagSpec){                                                     \
    .name = flag_string_from_cstr(name),                                                             \
    .desc = flag_string_from_cstr(desc),                                                             \
    .alias = flag_string_from_cstr(alias),                                                           \
    .bind = (FlagBind){.kind=E, .as.FName=bind},                                                     \
  };                                                                                                 \
}                                                                                                    \

FLAG_KINDS
#undef X

#endif // FLAG_IMPLEMENTATION

#endif // FLAG_H
