// paris/square-benches.ts test: geo square_benches.hpp against golden/square-benches.ts (every squareBenches call on real tiles, two ok masks).
//   clang++ -std=c++17 -O1 -ffp-contract=off -Iruntime/base -Iruntime/geo -Iruntime/tests runtime/tests/square_benches_test.cpp -o runtime/build/square_benches_test && runtime/build/square_benches_test
#include <cstdio>
#include <fstream>
#include <sstream>
#include "json.hpp"
#include "golden.hpp"
#include "square_benches.hpp"
#include "tile_build.hpp"

using namespace geo;

static std::string fpOf(const Model& m) {
  static std::map<const Model*, std::string> memo;
  auto it = memo.find(&m);
  if (it != memo.end()) return it->second;
  MeshBuilder o; m.build(o);
  const MeshHash h = hashMesh(o);
  char b[16]; std::snprintf(b, sizeof b, "%08x", h.hP);
  return memo[&m] = std::to_string(h.nv) + ":" + b;
}

int main(int argc, char** argv) {
  { std::ifstream f("runtime/data/cities/paris-centre/places/square-benches.json"); std::stringstream ss; ss << f.rdbuf(); loadSquareBenches(Json::parse(ss.str())); }
  golden::Lines f(argc > 1 ? argv[1] : "runtime/tests/golden/square-benches.jsonl");
  std::string line;
  int ok = 0, bad = 0; size_t calls = 0;
  while (f.next(line)) {
    const Json& j = f.rec(line);
    std::vector<SquareArea> areas;
    for (const Json& a : j["areas"].a) { SquareArea s; for (size_t i = 0; i + 1 < a.a.size(); i += 2) s.ring.push_back({a.a[i].n, a.a[i + 1].n}); areas.push_back(s); }
    const LatLon origin{j["origin"]["lat"].n, j["origin"]["lon"].n};
    const bool mask = j["mode"].s == "mask";
    std::vector<std::tuple<std::string, double, double, double>> got;
    squareBenches(areas, origin,
      [mask](double x, double z) { return !mask || (toInt32(jsRound(x * 3 + z * 7)) & 3) != 0; },
      [&](const Model& m, double x, double z, double h) { got.emplace_back(fpOf(m), x, z, h); });
    const auto& want = j["calls"].a;
    bool same = got.size() == want.size();
    for (size_t i = 0; same && i < got.size(); i++) {
      const auto& w = want[i].a;
      auto close = [](double a, double b) { return a == b || std::fabs(a - b) <= 1e-12 * std::fmax(1.0, std::fmax(std::fabs(a), std::fabs(b))); };
      same = std::get<0>(got[i]) == w[0].s && close(std::get<1>(got[i]), w[1].n) && close(std::get<2>(got[i]), w[2].n) && close(std::get<3>(got[i]), w[3].n);
    }
    calls += want.size();
    if (same) ok++; else { bad++; if (bad < 10) std::printf("FAIL %s %s (%zu vs %zu calls)\n", j["tile"].s.c_str(), j["mode"].s.c_str(), got.size(), want.size()); }
  }
  std::printf("square_benches: %d/%d tile runs exact (%zu calls)\n", ok, ok + bad, calls);
  return bad ? 1 : 0;
}
