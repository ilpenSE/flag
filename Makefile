test: test.cpp flag.hpp Makefile
	clang++ -g -D_GLIBCXX_DEBUG -fsanitize=address,undefined -std=c++20 -o test test.cpp
