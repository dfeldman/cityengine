// treekit/rng.hpp — tools/treekit/rng.py: stream(seed, *keys) = np.random.default_rng([seed & 0xFFFFFFFF, *keys & 0xFFFFFFFF]).
// Replicates NumPy 2.x: SeedSequence (pool of 4 uint32) -> PCG64 (XSL-RR 128/64) -> Generator.uniform / normal (ziggurat) / integers.
// Bit-exact with numpy; the only libm calls are log1p/exp in the rare ziggurat tail/wedge paths.
#pragma once
#include <cmath>
#include <cstdint>
#include <cstring>
#include <initializer_list>
#include <vector>

#include "ziggurat_tables.hpp"

namespace geo {
namespace treekit {

namespace seedseq {  // numpy/random/bit_generator.pyx
constexpr uint32_t INIT_A = 0x43b0d7e5u, MULT_A = 0x931e8875u, INIT_B = 0x8b51f9ddu, MULT_B = 0x58f38dedu;
constexpr uint32_t MIX_MULT_L = 0xca01f9ddu, MIX_MULT_R = 0x4973f715u;
constexpr int XSHIFT = 16;  // DEFAULT_POOL_SIZE(4) * 32 / 2
inline uint32_t hashmix(uint32_t value, uint32_t& hash_const) {
  value ^= hash_const;
  hash_const *= MULT_A;
  value *= hash_const;
  value ^= value >> XSHIFT;
  return value;
}
inline uint32_t mix(uint32_t x, uint32_t y) {
  uint32_t result = (MIX_MULT_L * x) - (MIX_MULT_R * y);
  result ^= result >> XSHIFT;
  return result;
}
// entropy: the uint32 words of the seed list (each key is already < 2^32, so one word each). Returns 4 uint64 (generate_state(4, uint64)).
inline void state4(const std::vector<uint32_t>& entropy, uint64_t out[4]) {
  uint32_t pool[4];
  uint32_t hc = INIT_A;
  for (int i = 0; i < 4; i++) pool[i] = hashmix(i < (int)entropy.size() ? entropy[i] : 0u, hc);
  for (int is = 0; is < 4; is++)
    for (int id = 0; id < 4; id++)
      if (is != id) pool[id] = mix(pool[id], hashmix(pool[is], hc));
  for (size_t is = 4; is < entropy.size(); is++)
    for (int id = 0; id < 4; id++) pool[id] = mix(pool[id], hashmix(entropy[is], hc));
  uint32_t hb = INIT_B;
  uint32_t w[8];
  for (int i = 0; i < 8; i++) {
    uint32_t d = pool[i % 4];
    d ^= hb;
    hb *= MULT_B;
    d *= hb;
    d ^= d >> XSHIFT;
    w[i] = d;
  }
  for (int i = 0; i < 4; i++) out[i] = (uint64_t)w[2 * i] | ((uint64_t)w[2 * i + 1] << 32);
}
}  // namespace seedseq

struct Generator {
  typedef unsigned __int128 u128;
  u128 state = 0, inc = 0;
  bool has_uint32 = false;
  uint32_t uinteger = 0;

  static u128 mk(uint64_t hi, uint64_t lo) { return ((u128)hi << 64) | lo; }
  static u128 mult() { return mk(2549297995355413924ULL, 4865540595714422341ULL); }
  void step() { state = state * mult() + inc; }

  explicit Generator(const std::vector<uint32_t>& entropy) {
    uint64_t v[4];
    seedseq::state4(entropy, v);
    u128 initstate = mk(v[0], v[1]), initseq = mk(v[2], v[3]);  // pcg64_set_seed(seed=val, inc=val+2)
    state = 0;
    inc = (initseq << 1) | 1u;
    step();
    state += initstate;
    step();
  }

  uint64_t next_uint64() {  // pcg_setseq_128_xsl_rr_64_random_r: step, then output
    step();
    uint64_t hi = (uint64_t)(state >> 64), lo = (uint64_t)state;
    uint64_t x = hi ^ lo;
    unsigned rot = (unsigned)(state >> 122);
    return rot ? (x >> rot) | (x << (64 - rot)) : x;
  }
  uint32_t next_uint32() {  // pcg64_next32: low half first, high half buffered
    if (has_uint32) { has_uint32 = false; return uinteger; }
    uint64_t n = next_uint64();
    has_uint32 = true;
    uinteger = (uint32_t)(n >> 32);
    return (uint32_t)(n & 0xffffffffu);
  }
  double next_double() { return (double)(next_uint64() >> 11) * (1.0 / 9007199254740992.0); }

  // random_standard_normal (distributions.c, ziggurat 256)
  double standard_normal() {
    const double NOR_R = 3.6541528853610088, NOR_INV_R = 0.27366123732975828;
    for (;;) {
      uint64_t r = next_uint64();
      int idx = (int)(r & 0xff);
      r >>= 8;
      int sign = (int)(r & 0x1);
      uint64_t rabs = (r >> 1) & 0x000fffffffffffffULL;
      double wi, fi, fim1 = 0;
      std::memcpy(&wi, &zig::wi_double_bits[idx], 8);
      double x = (double)rabs * wi;
      if (sign & 0x1) x = -x;
      if (rabs < zig::ki_double[idx]) return x;
      if (idx == 0) {
        for (;;) {
          double xx = -NOR_INV_R * std::log1p(-next_double());
          double yy = -std::log1p(-next_double());
          if (yy + yy > xx * xx) return ((rabs >> 8) & 0x1) ? -(NOR_R + xx) : NOR_R + xx;
        }
      } else {
        std::memcpy(&fi, &zig::fi_double_bits[idx], 8);
        std::memcpy(&fim1, &zig::fi_double_bits[idx - 1], 8);
        if (((fim1 - fi) * next_double() + fi) < std::exp(-0.5 * x * x)) return x;
      }
    }
  }
  // Generator.uniform(low, high): low + (high - low) * next_double
  double uniform(double low, double high) { return low + (high - low) * next_double(); }
  double uniform() { return next_double(); }
  // Generator.normal(loc, scale): loc + scale * standard_normal
  double normal(double loc, double scale) { return loc + scale * standard_normal(); }
  // Generator.integers(0, n) (int64, high exclusive): buffered Lemire on the 32-bit stream (numpy _bounded_integers)
  int64_t integers(int64_t low, int64_t high) {
    uint64_t rng = (uint64_t)(high - 1 - low);
    if (rng == 0) return low;
    uint32_t rng_excl = (uint32_t)rng + 1u;
    uint64_t m = (uint64_t)next_uint32() * rng_excl;
    uint32_t leftover = (uint32_t)(m & 0xFFFFFFFFu);
    if (leftover < rng_excl) {
      uint32_t threshold = (0xFFFFFFFFu - (uint32_t)rng) % rng_excl;
      while (leftover < threshold) {
        m = (uint64_t)next_uint32() * rng_excl;
        leftover = (uint32_t)(m & 0xFFFFFFFFu);
      }
    }
    return low + (int64_t)(m >> 32);
  }
};

// rng.py stream(seed, *keys)
inline Generator stream(int64_t seed, std::initializer_list<int64_t> keys) {
  std::vector<uint32_t> e;
  e.push_back((uint32_t)((uint64_t)seed & 0xFFFFFFFFu));
  for (int64_t k : keys) e.push_back((uint32_t)((uint64_t)k & 0xFFFFFFFFu));
  return Generator(e);
}

}  // namespace treekit
}  // namespace geo
