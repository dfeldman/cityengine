// clocks test: runtime/geo/clocks.hpp (render/clocks.ts clockTime, handAngles, Clocks.raise) against golden/out/clocks.jsonl (golden/clocks.ts, run on the real source on a NullEngine).
// time lines: the hour and minute hand angles in the four zones across the daylight-saving switches; hands line: each hand's mesh position + own-frame vertices and normals
// (the C++ bakes position into the vertices, so the sum is compared, at 1e-6: the TS streams are Float32; the colour channel carries the pivot there).
//   clang++ -std=c++17 -O1 -ffp-contract=off -Iruntime/base -Iruntime/geo -Iruntime/tests runtime/tests/clocks_test.cpp -o runtime/build/clocks_test && runtime/build/clocks_test
#include <cstdio>
#include <fstream>
#include "clocks.hpp"
#include "golden.hpp"
#include "compare.hpp"

using namespace geo;

int main(int argc, char** argv) {
  golden::Lines f(argc > 1 ? argv[1] : "runtime/tests/golden/clocks.jsonl");
  if (!f) { std::printf("FAIL no golden\n"); return 1; }
  std::string line;
  long checks = 0, bad = 0, times = 0, hands = 0;
  auto fail = [&](const std::string& what, const std::string& d) { bad++; if (bad <= 8) std::printf("  FAIL %s: %s\n", what.c_str(), d.c_str()); };
  while (f.next(line)) {
    if (line.empty()) continue;
    const Json& g = f.rec(line);
    if (g["kind"].s == "time") {
      const clocks::Time t = clocks::clockTime((int64_t)g["ms"].n, g["tz"].s);
      const clocks::Angles a = clocks::handAngles(t);
      Json got = Json::object(); got.set("h", t.h); got.set("m", t.m); got.set("hour", a.hour); got.set("minute", a.minute);
      Json want = Json::object(); for (const char* k : {"h", "m", "hour", "minute"}) want.set(k, g[k].n);
      const std::string d = jsonDiff(want, got);
      checks++; times++;
      if (!d.empty()) fail(jsNumberToString(g["ms"].n) + " " + g["tz"].s, d);
    } else {
      std::vector<ClockReq> reqs;
      for (const Json& c : g["clocks"].a) { ClockReq r; r.x = c["x"].n; r.y = c["y"].n; r.z = c["z"].n; r.nx = c["nx"].n; r.nz = c["nz"].n; r.r = c["r"].n;
        if (c.has("hands")) { r.hasHands = true; r.hands = {c["hands"].a[0].n, c["hands"].a[1].n, c["hands"].a[2].n}; } reqs.push_back(r); }
      MeshBuilder mb;
      clocks::raise(reqs, mb, [](double, double) { return 0.0; });
      if (g["hands"].a.size() * 4 != mb.vertexCount()) { fail("hands", "count " + std::to_string(mb.vertexCount())); continue; }
      for (size_t h = 0; h < g["hands"].a.size(); h++) {
        const Json& w = g["hands"].a[h];
        for (int v = 0; v < 4; v++) {
          const size_t i = h * 4 + v;
          for (int k = 0; k < 3; k++) {
            checks += 2; hands++;
            if (!numEq(w["pos"].a[k].n + w["P"].a[v * 3 + k].n, mb.positions[i * 3 + k], 1e-6)) fail(w["name"].s, "position");
            if (!numEq(w["N"].a[v * 3 + k].n, mb.normals[i * 3 + k], 1e-6)) fail(w["name"].s, "normal");
          }
        }
        // the shader's pivot and flag: hand h is the hour (0) or minute (1) of its dial
        const size_t i = h * 4;
        checks++;
        if (mb.colors[i * 4 + 3] != (double)(h % 2) || !numEq(mb.colors[i * 4], w["pos"].a[0].n, 1e-9)) fail(w["name"].s, "pivot");
      }
    }
  }
  std::printf("clocks: %ld checks, %ld times, %ld hand vertices, %ld mismatches\n", checks, times, hands, bad);
  return bad ? 1 : 0;
}
