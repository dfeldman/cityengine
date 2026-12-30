// collide test: the rider's pedestrian bump (game.ts:4112-4148) — sim/common.hpp overlap / segmentHits (collide.ts) and game/loop.hpp tumbleRollAt (rider.ts tumbleRoll)
// against golden/out/collide.jsonl (golden/collide.ts), plus golden-free checks of bumpBanner (game.ts:4082 / :4141, inline in the TS: no golden).
//   clang++ -std=c++17 -O1 -ffp-contract=off -Iruntime/base -Iruntime/geo -Iruntime/tests runtime/tests/collide_test.cpp -o runtime/build/collide_test && runtime/build/collide_test
#include <cstdio>
#include <fstream>
#include "compare.hpp"
#include "game/loop.hpp"
#include "words/words.hpp"

using namespace geo;

static sim::Box boxOfJson(const Json& j) { return {j["x"].n, j["z"].n, j["heading"].n, j["halfLen"].n, j["halfWid"].n}; }

int main(int argc, char** argv) {
  std::ifstream f(argc > 1 ? argv[1] : "runtime/golden/out/collide.jsonl");
  if (!f) { std::printf("FAIL no golden (npx vite-node runtime/golden/collide.ts)\n"); return 1; }
  std::string line; long checks = 0, bad = 0, segHits = 0, ovHits = 0, rolls = 0;
  auto fail = [&](const char* k, long i, double want, double got) { bad++; if (bad <= 8) std::printf("  FAIL %s #%ld: want %.17g got %.17g\n", k, i, want, got); };
  long i = 0;
  while (std::getline(f, line)) {
    if (line.empty()) continue;
    const Json g = Json::parse(line); i++;
    if (g["kind"].s == "seg") {
      const bool got = sim::segmentHits(boxOfJson(g["box"]), g["a"].a[0].n, g["a"].a[1].n, g["b"].a[0].n, g["b"].a[1].n);
      checks++; if (got != g["hit"].b) fail("seg", i, g["hit"].b, got); segHits += got;
    } else if (g["kind"].s == "ov") {
      const bool got = sim::overlap(boxOfJson(g["a"]), boxOfJson(g["b"]));
      checks++; if (got != g["hit"].b) fail("ov", i, g["hit"].b, got); ovHits += got;
    } else if (g["kind"].s == "roll") {
      const int side = (int)g["side"].n; const double dt = g["dt"].n;
      double t = 0;  // rider.ts: tumbleT starts at 0 and each call adds dt first
      for (const Json& r : g["rolls"].a) {
        t += dt; const std::optional<double> got = game::tumbleRollAt(t, side);
        checks++; rolls++;
        if (r.isNull()) { if (got) fail("roll-null", i, NAN, *got); break; }
        if (!got || !numEq(r.n, *got, 1e-12)) fail("roll", i, r.n, got ? *got : NAN);
      }
    }
  }
  const auto fr = words::load(".", "paris-centre"), en = words::load(".", "san-francisco");
  const words::Shouts &french = fr->shouts, &english = en->shouts;
  // bumpBanner: game.ts:4141-4144 / :4082-4083 (golden-free: the words are inline in the TS frame)
  auto chk = [&](const char* k, const std::string& want, const std::string& got) { checks++; if (want != got) { bad++; std::printf("  FAIL %s: want '%s' got '%s'\n", k, want.c_str(), got.c_str()); } };
  chk("dog paris", "Attention au chien !", game::bumpBanner({"dog", false, false, 1, 4}, french).first);
  chk("lead sf", "Hey, easy!", game::bumpBanner({"dog's lead", false, false, 1, 5}, english).first);
  chk("lead sub", "clipped a dog's lead · 5 this ride", game::bumpBanner({"dog's lead", false, false, 1, 5}, english).second);
  chk("ped paris", "Pardon !", game::bumpBanner({"pedestrian", false, false, 1, 3}, french).first);
  chk("runner sf", "Watch it!", game::bumpBanner({"runner", false, false, -1, 1}, english).first);
  chk("car", "Bonk!", game::bumpBanner({"bus", true, true, 1, 2}, french).first);
  chk("car sub", "bumped a bus in the junction · 2 this ride", game::bumpBanner({"bus", true, true, 1, 2}, french).second);
  std::printf("collide: %ld checks (seg hits %ld, overlaps %ld, roll frames %ld), %ld mismatches\n", checks, segHits, ovHits, rolls, bad);
  return bad || segHits == 0 || ovHits == 0 || rolls == 0 ? 1 : 0;
}
