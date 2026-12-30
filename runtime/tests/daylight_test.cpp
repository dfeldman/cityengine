// render/facade-material.ts setTimeOfDay/setWeather, city-looks.ts applyCityLook, sky.ts dome uniforms against golden/out/daylight.jsonl (npx vite-node runtime/golden/daylight.ts)
//   clang++ -std=c++17 -O1 -ffp-contract=off -Iruntime/base -Iruntime/geo -Iruntime/tests runtime/tests/daylight_test.cpp -o runtime/build/daylight_test && runtime/build/daylight_test
#include "daylight.hpp"
#include "golden.hpp"
#include "profile/profile.hpp"
#include "compare.hpp"
#include <cstdio>

using namespace geo;
using namespace geo::daylight;

/** the goldens name cities, also ones that are only a name */
static geo::profile::DayLook lookOf(const std::string& city) {
  const char* of = city.rfind("sf", 0) == 0 || city.rfind("san-francisco", 0) == 0 ? "san-francisco" : city.rfind("paris", 0) == 0 ? "paris-centre" : nullptr;
  return of ? geo::profile::load(".", of)->light.day : geo::profile::DayLook();
}
int main() {
  golden::Lines f("runtime/tests/golden/daylight.jsonl");
  if (!f) { std::printf("no golden runtime/tests/golden/daylight.jsonl\n"); return 2; }
  auto name = [](const std::string& s, const char* const* names, int n) { for (int i = 0; i < n; i++) if (s == names[i]) return i; return 0; };
  const char* const H[] = {"dawn", "day", "dusk", "night"}; const char* const W[] = {"clear", "overcast", "rain"};
  int rows = 0, bad = 0, inexact = 0, vals = 0; double maxRel = 0;
  std::string line;
  auto cmp = [&](double want, double got, const char* what, const std::string& row) {
    vals++;
    if (want == got) return;
    inexact++;
    const double r = std::fabs(want - got) / std::max(1e-300, std::fabs(want));
    maxRel = std::max(maxRel, r);
    { bad++; if (bad < 10) std::printf("  MISMATCH %s %s: want %.17g got %.17g\n", row.c_str(), what, want, got); }
  };
  while (f.next(line)) {
    if (line.empty()) continue;
    const Json& j = f.rec(line);
    rows++;
    const std::string row = j["city"].s + "/" + j["hour"].s + "/" + j["weather"].s + (j["fog"].b ? "" : "/nofog");
    const State s = ride(lookOf(j["city"].s), (TimeOfDay)name(j["hour"].s, H, 4), (Weather)name(j["weather"].s, W, 3), j["fog"].b);
    const Dome d = dome(s);
    auto v3 = [&](const char* k, const V3& v) { cmp(j[k][0].n, v.x, k, row); cmp(j[k][1].n, v.y, k, row); cmp(j[k][2].n, v.z, k, row); };
    v3("sun", s.d.sun); v3("sunColour", s.d.sunColour); v3("skyColour", s.d.skyColour); v3("groundColour", s.d.groundColour);
    v3("fogColour", s.d.fogColour); v3("zenith", s.d.zenith); v3("horizon", s.d.horizon); v3("shade", d.shade);
    cmp(j["fogDensity"].n, s.d.fogDensity, "fogDensity", row); cmp(j["night"].n, s.NIGHT, "night", row); cmp(j["overcast"].n, s.OVERCAST, "overcast", row);
    cmp(j["wetness"].n, s.WETNESS, "wetness", row); cmp(j["domeNight"].n, d.night, "domeNight", row); cmp(j["cover"].n, d.cover, "cover", row);
    cmp(j["pbrFog"].n, pbrFogDensity(s), "pbrFog", row);
  }
  std::printf("daylight_test: %d rows, %d values, %d not bit-equal (max rel %.2g), %d failures\n", rows, vals, inexact, maxRel, bad);
  return bad ? 1 : (rows ? 0 : 2);
}
