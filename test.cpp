// clang++ -std=c++20 test.cpp -o test && ./test --help

// define this if you don't want whole unistd.h/windows.h included
// but it won't really check terminal capabilities only checks NO_COLOR env variable
//#define FLAG_NO_TTY_CHECK
#include "flag.hpp"
#include <vector>

// Using printers from implementation detail, this is for example case but you can do that
using flag::detail::println;
using flag::detail::eprintln;

std::optional<int> foo;
std::string_view bar = "<default bar>";
bool help = false;

bool baz_provided;
std::optional<std::string_view> baz_value;

// This table is checked at compile-time if any redefinition happened or not
constexpr flag::Table commands{{
  {.name="--help", .desc="Print this message", .alias="-h",   .bind=&help},
  {.name="--foo",  .desc="Foo description",    .alias="-f",   .bind=&foo},
  {.name="--bar",  .desc="Bar description",    .alias="-b",   .bind=&bar},
  {.name="baz",    .desc="Baz description",    .alias="bozo", .bind=flag::Toggle{.set=&baz_provided, .value=&baz_value}},
}};

int main(int argc, char **argv) {
  const char *program_name = flag::shift(argc, argv);
  std::vector<std::string_view> positionals{};

  {
    flag::Parser p{commands};
    while (p.next(argc, argv)) { // Poll an arg
      auto c = p.current;

      if (p.error != flag::Error::None) { // Check error
        eprintln("ERROR: {}: {}", c, p.error); // Report error
        return 1;
      }

      // Interpreting positional args
      if (p.positional) {
        if (c == "-") println("read from stdin"); // POSIX convention
        else positionals.push_back(c);
      }
    }
  }

  // Checking if --help is present
  if (help) {
    commands.usage(program_name);
    return 0;
  }

  if (positionals.size() > 0) {
    println("positinal args:");
    for (auto p : positionals) {
      println("{}", p);
    }
    println("--------------------");
  }

  // Check and print foo's value
  if (foo) {
    println("foo: {}", *foo);
  } else println("foo not provided");

  // Check if a form is provided or not
  if (baz_provided) {
    if (baz_value) { // Get its value with check because we supply std::optional<int> to the table
      println("-fbaz provided with arg: {}", *baz_value);
    } else println("-fbaz provided without arg");
  } else println("-fbaz not provided!");

  // Can directly print bar because bar has default value
  println("bar: {}", bar);
}
