// golf test: runtime/geo/golf.hpp (render/sf/golf.ts inGolfCourse + game.ts conformTile's golf filter) against golden/out/golf.jsonl (golden/golf.ts): the outline's inside/outside over a 120 x 120
// lattice, and 60 synthetic tiles' plantings (with and without plantingY) after the filter.
//   clang++ -std=c++17 -O1 -ffp-contract=off -Iruntime/base -Iruntime/geo -Iruntime/tests runtime/tests/golf_test.cpp -o runtime/build/golf_test
#include <cstdio>
#include <fstream>
#include "compare.hpp"
#include "golden.hpp"
#include "golf.hpp"
#include "profile/profile.hpp"

using namespace geo;

int main(int argc, char** argv) {
  const std::string gpath = argc > 1 ? argv[1] : "runtime/tests/golden/golf.jsonl";
  golden::Lines gf(gpath);
  if (!gf) { std::printf("FAIL no golden %s\n", gpath.c_str()); return 1; }
  const golf::Courses course = golf::coursesOf(profile::load(".", "san-francisco")->places<places::GolfCourses>(), Projection({37.793, -122.412}));
  std::string line; long checks = 0, bad = 0, tiles = 0, dropped = 0, inside = 0;
  auto fail = [&](const std::string& w, const std::string& d) { bad++; if (bad <= 10) std::printf("  FAIL %s: %s\n", w.c_str(), d.c_str()); };
  while (gf.next(line)) {
    if (line.empty()) continue;
    const Json& g = gf.rec(line);
    if (g["kind"].s == "grid") {
      const int n = (int)g["n"].n; const std::string& bits = g["bits"].s;
      for (int i = 0; i < n; i++) for (int j = 0; j < n; j++) {
        const double x = g["x0"].n + ((g["x1"].n - g["x0"].n) * i) / (n - 1), z = g["z0"].n + ((g["z1"].n - g["z0"].n) * j) / (n - 1);
        const bool got = course.contains(x, z); checks++; inside += got;
        if (got != (bits[(size_t)i * n + j] == '1')) fail("grid", std::to_string(i) + "," + std::to_string(j));
      }
    } else {
      TileData t;
      for (const Json& a : g["areas"].a) { TileArea ar; ar.kind = a["kind"].s; for (const Json& v : a["ring"].a) ar.ring.push_back(v.n); t.areas.push_back(std::move(ar)); }
      for (const Json& v : g["plantings"].a) t.plantings.push_back(v.n);
      if (g["plantingY"].type == Json::Arr) { std::vector<double> y; for (const Json& v : g["plantingY"].a) y.push_back(v.n); t.plantingY = y; }
      dropped += golf::conformGolf(t, course); tiles++; checks += 2;
      const Json& op = g["outP"];
      if (op.a.size() != t.plantings.size()) { fail("tile " + std::to_string(tiles), "kept count"); continue; }
      for (size_t i = 0; i < op.a.size(); i++) if (op.a[i].n != t.plantings[i]) { fail("tile " + std::to_string(tiles), "planting " + std::to_string(i)); break; }
      if (g["outY"].type == Json::Arr) {
        if (!t.plantingY || t.plantingY->size() != g["outY"].a.size()) { fail("tile " + std::to_string(tiles), "plantingY count"); continue; }
        for (size_t i = 0; i < g["outY"].a.size(); i++) if (g["outY"].a[i].n != (*t.plantingY)[i]) { fail("tile " + std::to_string(tiles), "plantingY " + std::to_string(i)); break; }
      } else if (t.plantingY) fail("tile " + std::to_string(tiles), "plantingY appeared");
    }
  }
  std::printf("golf: %ld checks (%ld inside points), %ld tiles, %ld plantings dropped, %ld bad\n", checks, inside, tiles, dropped, bad);
  if (!checks || !tiles || !dropped) { std::printf("FAIL compared nothing\n"); return 1; }
  std::printf(bad ? "FAIL\n" : "ok\n");
  return bad ? 1 : 0;
}
