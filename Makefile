CXX = clang++

CXXFLAGS = -std=c++20

ifeq ($(r), 1)
	CXXFLAGS += -O3 -DNDEBUG
else
	CXXFLAGS += -g -O0 -fsanitize=address,undefined
endif

test: test.cpp flag.hpp Makefile
	clang++ $(CXXFLAGS) -o test test.cpp
