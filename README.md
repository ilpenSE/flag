# Command Line Arg/Flag Parser

- File `flag.hpp` contains parser and everything.
- It's self-contained and implementation is given
- Documentation is in header file itself or you can read source code
- Extracted from [my B compiler's flag parser](https://github.com/ilpenSE/b)

## Quick Start
- Build the example given by the repo:
```bash
c++ -std=c++20 main.cpp -o main
./main --help
```

- Or include it to your project: (Requires >=C++20)
```cpp
#include "flag.hpp"

constexpr flag::Table flags{{
    {.name="--help", .desc="Print this help message", .alias="-h"},
    // ...Add more
}};

int main(int argc, char **argv)
{
    const char *program_name = *argv;
    flag::Parser p{flags};
    if (!p.parse(argc, argv)) {
        p.usage(program_name, stderr);
        return 1;
    }

    if (p.has("--help")) {
        p.usage(program_name, stdout);
        return 0;
    }
}
```
