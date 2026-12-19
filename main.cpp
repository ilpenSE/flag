// c++ -std=c++20 main.cpp -o main
#include "flag.hpp"
#include <iostream>

constexpr flag::Table tbl{{
  {.name="--help", .desc="Print this help message", .alias="-h"},
  {.name="--foo",  .desc="Foo", .kind=flag::Kind::Int},
  {.name="--bar",  .desc="Bar", .kind=flag::Kind::Str},
  {.name="baz",  .desc="Baz", .kind=flag::Kind::Directive},
}};

int main(int argc, char **argv)
{
  const char *program_name = *argv;

  flag::Parser p{tbl};
  if (!p.parse(argc, argv)) {
    p.usage(program_name, stderr);
    return 1;
  }

  if (p.has("--help")) {
    p.usage(program_name, stdout);
    return 0;
  }

  if (auto i = p.get_int("--foo"); i) {
    std::cout << "foo: " << *i << std::endl;
    return 0;
  }

  if (auto s = p.get("--bar"); s) {
    std::cout << "bar: " << *s << std::endl;
    return 0;
  }

  // Check if -fbaz or -fno-baz provided
  if (p.has("baz")) {
    // Check -fbaz or -fno-baz situation
    if (p.provided("baz")) {
      std::cout << "-fbaz provided!" << std::endl;
    } else {
      std::cout << "-fno-baz provided!" << std::endl;
    }
  }
}
