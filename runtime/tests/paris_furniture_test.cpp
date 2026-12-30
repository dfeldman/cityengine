// paris/furniture.ts + famous-lamps.ts test: geo boulevard_furniture.hpp against golden/paris-furniture.ts (FNV-1a of the Float32/Uint32 streams + affiche faces).
//   clang++ -std=c++17 -O1 -ffp-contract=off -Iruntime/base -Iruntime/geo -Iruntime/tests runtime/tests/paris_furniture_test.cpp -o runtime/build/paris_furniture_test && runtime/build/paris_furniture_test
#include <cstdio>
#include <fstream>
#include <map>
#include "json.hpp"
#include "golden.hpp"
#include "boulevard_furniture.hpp"
#include "tile_build.hpp"

using namespace geo;
using Case = std::pair<std::string, std::function<void(MeshBuilder&)>>;

int main(int argc, char** argv) {
  std::vector<Case> cases;
  auto add = [&](const std::string& n, std::function<void(MeshBuilder&)> f) { cases.push_back({n, std::move(f)}); };
  const std::vector<double> SEEDS = {0, 1, 2, 3, 5, 7, 11, 13, 100, 12345, -3, 987654321, 4294967299.0};
  auto sn = [](double s) { return jsNumberToString(s); };
  for (auto sf : std::vector<std::pair<double, bool>>{{1, true}, {1, false}, {0.85, true}, {0.8, false}, {0.5, true}, {1.3, true}})
    add("lanternParis." + sn(sf.first) + "." + (sf.second ? "true" : "false"), [sf](MeshBuilder& o) { lanternBoulevard(o, 0.3, 2, -0.4, sf.first, sf.second); });
  add("lanternParis.default", [](MeshBuilder& o) { lanternBoulevard(o, 0, 0, 0); });
#define N(n) add(#n, [](MeshBuilder& o) { n(o); })
  N(boulevardLamp); N(boulevardLampTaped); N(boulevardLampConsole); N(boulevardWallLamp); N(boulevardBench); N(wallaceFountain); N(horodateur); N(laPosteBox); N(plankBench);
#undef N
  for (auto ss : std::vector<std::pair<bool, double>>{{true, 0}, {true, 1}, {true, 7}, {false, 0}, {false, 5}, {false, 12}, {true, 4294967299.0}, {false, 33}})
    add(std::string("parisBusStop.") + (ss.first ? "true." : "false.") + sn(ss.second), [ss](MeshBuilder& o) { boulevardBusStop(o, ss.first, ss.second); });
  add("parisBusStop.default", [](MeshBuilder& o) { boulevardBusStop(o); });
  for (double s : SEEDS) add("sucette." + sn(s), [s](MeshBuilder& o) { sucette(o, s); });
  add("sucette.default", [](MeshBuilder& o) { sucette(o); });
  add("treePit.true", [](MeshBuilder& o) { treePit(true).build(o); });
  add("treePit.false", [](MeshBuilder& o) { treePit(false).build(o); });
  for (double s : SEEDS) add("jardiniere." + sn(s), [s](MeshBuilder& o) { jardiniere(o, s); });
  for (double s : SEEDS) add("boxwoodPot." + sn(s), [s](MeshBuilder& o) { boxwoodPot(o, s); });
  for (double s : SEEDS) add("parisPanel." + sn(s), [s](MeshBuilder& o) { boulevardPanel(o, s); });
  for (double s : SEEDS) add("cafeBoard." + sn(s), [s](MeshBuilder& o) { cafeBoard(o, s); });
  for (double s : {0, 1, 2, 3, 5, 7}) add("stoneBench." + sn(s), [s](MeshBuilder& o) { stoneBench(o, s); });
  add("steelBench.false", [](MeshBuilder& o) { steelBench(o, false); });
  add("steelBench.true", [](MeshBuilder& o) { steelBench(o, true); });
  add("steelBench.default", [](MeshBuilder& o) { steelBench(o); });
  add("champsElyseesMast", [](MeshBuilder& o) { champsElyseesMast(o); });
  add("marechauxMast", [](MeshBuilder& o) { marechauxMast(o); });

  std::map<std::string, const Json*> want;
  golden::Lines gold(argc > 1 ? argv[1] : "runtime/tests/golden/paris-furniture.jsonl");
  if (!gold) { std::puts("FAIL no golden"); return 1; }
  for (std::string line; gold.next(line);) { const Json& j = gold.rec(line); want[j["case"].s] = &j; }
  int ok = 0, bad = 0;
  for (auto& c : cases) {
    MeshBuilder o;
    AFFICHES.erase(&o);  // builders are stack objects: addresses repeat
    c.second(o);
    const MeshHash h = hashMesh(o);
    Json got = golden::meshCase(c.first, h);
    Json faces = Json::array();   // [x,y,z,nx,nz,hw,hh,family,lit,seed,k,kind|null,tilt|null]
    for (const AfficheFace& g : affichesOf(o)) {
      Json f = Json::array();
      for (double v : {g.x, g.y, g.z, g.nx, g.nz, g.hw, g.hh}) f.push(v);
      f.push(g.family); f.push(g.lit); f.push((double)g.seed); f.push((double)g.k);
      f.push(g.kind ? Json(*g.kind) : Json()); f.push(g.tilt ? Json(*g.tilt) : Json());
      faces.push(f);
    }
    got.set("aff", faces);
    const std::string bad1 = golden::unsoundMesh(o);
    auto it = want.find(c.first);
    if (it == want.end() && remaking()) { gold.add(got); ok++; continue; }
    if (it == want.end()) { std::printf("NOGOLDEN %s\n", c.first.c_str()); bad++; continue; }
    const std::string why = bad1.empty() ? jsonDiff(*it->second, got, 0) : " " + bad1;
    if (why.empty()) ok++; else { bad++; std::printf("FAIL %s:%s\n", c.first.c_str(), why.c_str()); }
    want.erase(it);
  }
  auto K = [&](const char* k, double v) {
    auto it = want.find(std::string("const.") + k);
    if (it == want.end()) { std::printf("NOGOLDEN const.%s\n", k); bad++; return; }
    if ((*it->second)["v"].n != v) { std::printf("FAIL const.%s %.17g vs %.17g\n", k, v, (*it->second)["v"].n); bad++; } else ok++;
    want.erase(it);
  };
  K("LN_H", LN_H); K("TAPED.every", TAPED.every); K("TAPED.hw", TAPED.hw); K("TAPED.hh", TAPED.hh); K("TAPED.y", TAPED.y);
  K("CE.h", CE.h); K("CE.arm", CE.arm); K("CE.rise", CE.rise); K("CE.baseR", CE.baseR); K("MAR.h", MAR.h); K("MAR.arm", MAR.arm);
  for (auto& kv : want) { std::printf("NOCODE %s\n", kv.first.c_str()); bad++; }
  std::printf("paris_furniture: %d/%zu cases exact\n", ok, cases.size() + 11);
  return bad ? 1 : 0;
}
