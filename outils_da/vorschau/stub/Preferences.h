#pragma once
#include <cstdint>
#include <cstddef>
struct Preferences { bool getBool(const char*, bool d){return d;} size_t getBytes(const char*, void*, size_t){return 0;}
  void putBool(const char*, bool){} void putBytes(const char*, const void*, size_t){} };
