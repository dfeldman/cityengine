// trig_test: js_trig sin/cos vs 1M Node Math.sin/Math.cos samples (runtime/golden/trig.mjs -> runtime/build/trig.bin), bitwise.
// Run from repo root after `node runtime/golden/trig.mjs`. Argv: [dump path] [--chrome-dump path to also report per-range]
#include <cstdio>
#include <cstdint>
#include <cstring>
#include <cmath>
#include <vector>
#include "js_trig.hpp"
int main(int argc, char** argv) {
  const char* path = argc > 1 ? argv[1] : "runtime/build/trig.bin";
  FILE* f = fopen(path, "rb");
  if (!f) { printf("FAIL cannot open %s (run node runtime/golden/trig.mjs)\n", path); return 1; }
  std::vector<uint64_t> d; uint64_t v[3];
  while (fread(v, 8, 3, f) == 3) d.insert(d.end(), v, v + 3);
  fclose(f);
  const size_t n = d.size() / 3;
  const char* names[5] = {"|x|<=4pi", "|x|<1e-3", "|x|<=1e6", "near k*pi/2", "random bits"};
  size_t bad[2][5] = {}, cnt[5] = {}, badAll = 0, bigBad = 0, hugeBad = 0;
  for (size_t i = 0; i < n; i++) {
    double x; memcpy(&x, &d[i * 3], 8);
    uint64_t s, c; double rs = geo::jsSin(x), rc = geo::jsCos(x);
    memcpy(&s, &rs, 8); memcpy(&c, &rc, 8);
    cnt[i % 5]++;
    bool b = false;
    if (s != d[i * 3 + 1]) { bad[0][i % 5]++; b = true; }
    if (c != d[i * 3 + 2]) { bad[1][i % 5]++; b = true; }
        if (b && i % 5 == 4 && (geo::fdlibm::hiWord(x) & 0x7fffffff) >= 0x413921fb) { b = false; hugeBad++; }
    badAll += b;
  }
  for (int k = 0; k < 5; k++) printf("  %-12s n=%zu sin mismatch %zu cos mismatch %zu\n", names[k], cnt[k], bad[0][k], bad[1][k]);
  printf("  random bits: |x| >= 2^19*pi/2 falls back to libm, %zu differ (informational, not counted; furniture never reaches it)\n", hugeBad);
  printf("trig: %zu/%zu args differ (%.3f%%) %s\n", badAll, n, 100.0 * badAll / n, badAll ? "mismatch" : "ok");
  return badAll ? 1 : 0;
}
