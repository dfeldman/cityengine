// tilehash.h — GP_TILEHASH=1: one "TILEHASH key exact sorted tris" line per built tile on stderr, to check that a tile's geometry does not depend on how
// the city's data arrived (whole city ingested at load vs streamed in a ring round the rider). `exact` hashes every part's arrays in part-name order;
// `sorted` is order-insensitive: a commutative sum over triangles, each hashed from its three corners (positions to 1 mm, rotation-free).
#pragma once
#include <algorithm>
#include <cmath>
#include <cstdint>
#include <cstdio>
#include <cstdlib>
#include <string>
#include <vector>

namespace th {
inline bool on() { static const bool v = [] { const char* e = std::getenv("GP_TILEHASH"); return e && *e && std::string(e) != "0"; }(); return v; }
inline uint64_t mix(uint64_t h, uint64_t v) { h ^= v + 0x9e3779b97f4a7c15ULL + (h << 6) + (h >> 2); return h * 0x100000001b3ULL; }
inline uint64_t q(double v) { return (uint64_t)(int64_t)std::llround(v * 1000); }
struct Acc {
  struct One { std::string name; uint64_t exact = 0, sorted = 0; int64_t tris = 0; };
  std::vector<One> parts;
  /** positions xyz (doubles or floats), indices; `extra` folds anything else (instance counts) into the exact hash */
  template <class P, class I> void add(const std::string& name, const P* pos, size_t nPos3, const I* idx, size_t nIdx, uint64_t extra = 0) {
    One o; o.name = name; o.exact = mix(14695981039346656037ULL, extra);
    for (size_t i = 0; i < nPos3; i++) o.exact = mix(o.exact, q((double)pos[i]));
    for (size_t i = 0; i < nIdx; i++) o.exact = mix(o.exact, (uint64_t)idx[i]);
    for (size_t t = 0; t + 2 < nIdx; t += 3) {
      uint64_t c[3];
      for (int k = 0; k < 3; k++) { const size_t v = (size_t)idx[t + k] * 3; c[k] = v + 2 < nPos3 ? mix(mix(mix(1, q((double)pos[v])), q((double)pos[v + 1])), q((double)pos[v + 2])) : 0; }
      std::sort(c, c + 3);
      o.sorted += mix(mix(mix(7, c[0]), c[1]), c[2]);
      o.tris++;
    }
    o.sorted += extra * 0x9e3779b97f4a7c15ULL;
    parts.push_back(std::move(o));
  }
  void print(const std::string& key) {
    std::stable_sort(parts.begin(), parts.end(), [](const One& a, const One& b) { return a.name < b.name; });
    uint64_t ex = 0, so = 0; int64_t tr = 0;
    for (const One& o : parts) { ex = mix(ex, o.exact); so += o.sorted; tr += o.tris; }
    std::fprintf(stderr, "TILEHASH %s %016llx %016llx %lld\n", key.c_str(), (unsigned long long)ex, (unsigned long long)so, (long long)tr);
    if (std::getenv("GP_TILEHASH_PARTS")) for (const One& o : parts) std::fprintf(stderr, "TILEHASH-PART %s %s %016llx %016llx %lld\n", key.c_str(), o.name.c_str(), (unsigned long long)o.exact, (unsigned long long)o.sorted, (long long)o.tris);
  }
};
}  // namespace th
