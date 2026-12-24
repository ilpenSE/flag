// clang++ -std=c++20 test.cpp -o test && ./test --help
#include "flag.hpp"
#include <unordered_map>

// Using printers from implementation detail, this is for example case but you can do that
using flag::detail::println;
using flag::detail::eprintln;

// This table is checked at compile-time if any redefinition happened or not
constexpr flag::Table commands{{
  {.name="--help", .desc="Print this help message", .alias="-h"},
  {.name="--foo",  .desc="Foo", .alias="-f", .kind=flag::Kind::Int},
  {.name="--bar",  .desc="Bar", .alias="-b", .kind=flag::Kind::Str},
}};

int main(int argc, char **argv) {
  std::unordered_map<std::string_view, flag::Value> flags;
  const char *program_name = flag::shift(argc, argv);
  {
    flag::Parser p{commands};
    while (p.next(argc, argv)) { // Poll an arg
      flag::Value &val = p.current;
      if (p.error != flag::Error::None) { // Check error
        eprintln("ERROR: {}: {}", val.name, p.error); // Report error
        return 1;
      }
      flags[val.name] = val; // Push it to flags hash map
    }
  }

  // Checking if --help is present
  if (flags.contains("--help")) {
    commands.usage(program_name);
    return 0;
  }

  // Helper for looking up from unordered_map, it uses find() from STL
  if (auto *v = flag::lookup(flags, "--foo")) {
    // Use unwrap here because checking integer for --foo is already handled in parser
    println("foo: {}", v->unwrap<int>());
  } // I can put else here and make --foo mandatory
}
