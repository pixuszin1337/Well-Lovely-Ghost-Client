#pragma once

#include <iostream>

inline int failures = 0;

#define CHECK(expr) \
    do { if (!(expr)) { ++failures; std::cerr << "FAIL line " << __LINE__ << ": " #expr "\n"; } } while (0)
