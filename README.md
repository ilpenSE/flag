# Pull-based CLI Flag Parser

- `flag.hpp` is for >=C++20
- `flag.h`   is for >=C11
- It's self-contained and implementation is given
- Documentation is in header file itself or you can read source code
- It has its own printer for usage (help messages and stuff)
- C++ version is extracted from [my B compiler](https://github.com/ilpenSE/b)'s flag parser
- C version is not complete!

## Quick Start

- Build the example given by the repo:

```bash
make && ./main --help
```

## What Do You Mean by "Pull-based"?

- It's like parsing an actual programming language with lexer. Because you pull and arg using `next()` and check for errors, then do whatever you want.
- This gives power to developer to manage enumerated args with user-friendly error messages.
- Let's say you have `--x` flag which is mapped to an enumeration in code and there're finite valid states.
- If your user gives invalid value, you can just check with every proper flag parser after fully parsing CLI.
- And you can print valid xs. But you cannot print valid xs if user doesn't provide value for x: `./prog --x`
- In this case, if parser manages all of the parsing, it'll just print `x requires a value`.
- But you, the developer, want to print valid xs if user doesn't provide any. You can't do that if parser manages
whole process. Maybe you can do that through lambdas but this only solves this specific problem and there'll be
several problems with this type of parsers. If developer wants a feature that library doesn't provide, there's no way but ditching this parser and parsing CLI manually or hacking the source code.
- This is the way I introduce pull-based API:

```cpp
#include "flag.hpp"

bool help;
std::optional<std::string_view> x;

constexpr flag::Table tbl{{
    {.name="--help", .desc="Print help message", .bind=&help},
    {.name="--x", .desc="Description for X", .bind=&x},
}};

enum class X { None, State1, State2, };

// to_x and to_string functions here to have conversion between X and std::string_view

void list_xs() {
    // Print valid xs
}

int main(int argc, char **argv) {
    const char *prog = flag::shift(argc, argv);
    flag::Parser p{tbl};
    while (p.next(argc, argv)) {
        if (p.error != flag::Error::None) {
            // Handle error cases
            if (p.current == "--x") {
                list_xs();
                eprintln("ERROR: x requires a value!");
            }
        }
    }

    if (x.has_value()) {
        X val = to_x(*x);
        if (val == X::None) eprintln("x is not valid X");
        else println("X: {}", to_string(*x));
    }
}
```
