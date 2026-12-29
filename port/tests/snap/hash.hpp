// snap/hash.hpp — the hash and the line of tests/world_snap.cpp. Floats go in by their bits: the smallest change shows.
#pragma once
#include <cstdint>
#include <cstdio>
#include <cstring>
#include <map>
#include <string>
#include <type_traits>
#include <vector>

namespace snap {

/** A 64-bit hash fed piece by piece (order counts). */
struct Hash {
  uint64_t h = 14695981039346656037ULL;
  void word(uint64_t v) {
    h = (h ^ v) * 0x9E3779B97F4A7C15ULL;
    h ^= h >> 29;
  }
  void bytes(const void* p, size_t n) {
    const unsigned char* c = (const unsigned char*)p;
    word(n);
    for (; n >= 8; c += 8, n -= 8) {
      uint64_t v;
      std::memcpy(&v, c, 8);
      word(v);
    }
    uint64_t v = 0;
    if (n) std::memcpy(&v, c, n), word(v);
  }
  Hash& operator<<(const std::string& s) { return bytes(s.data(), s.size()), *this; }
  Hash& operator<<(const char* s) { return *this << std::string(s); }
  template <class T, class = std::enable_if_t<std::is_arithmetic_v<T> || std::is_enum_v<T>>> Hash& operator<<(T v) {
    uint64_t w = 0;
    std::memcpy(&w, &v, sizeof v);
    return word(w), *this;
  }
  template <class T> Hash& operator<<(const std::vector<T>& v) {
    word(v.size());
    for (const T& x : v) *this << x;
    return *this;
  }
  /** an engine array (PackedVector3Array and the like): plain floats or ints without padding */
  template <class A> void packed(const A& a) {
    if (a.size()) bytes(a.ptr(), (size_t)a.size() * sizeof(*a.ptr()));
    else word(0);
  }
};

/** The lines of one place (a tile, the city): kept till the place is finished, so that a second build of a tile replaces the first. */
struct Lines {
  std::map<std::string, std::string> all;
  std::map<std::string, int> seen;
  /** n: vertices, instances or entries */
  void add(std::string name, long long n, const Hash& h) {
    for (char& c : name) if (c == ' ' || c == '\t' || c == '\n') c = '_';
    if (const int k = seen[name]++) name += "#" + std::to_string(k);
    char b[64];
    std::snprintf(b, sizeof b, "%lld %016llx", n, (unsigned long long)h.h);
    all[name] = b;
  }
  /** "place name count hash", by name */
  void print(FILE* f, const std::string& place) const {
    for (const auto& kv : all) std::fprintf(f, "%s %s %s\n", place.c_str(), kv.first.c_str(), kv.second.c_str());
    std::fflush(f);
  }
};

}  // namespace snap
