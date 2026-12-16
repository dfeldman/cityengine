// shop interiors test: port/geo/shop_interiors.hpp (render/shop-interiors.ts + shop-interiors-layout.ts) against golden/out/shop-interiors-<city>.jsonl
// (golden/shop-interiors.ts): the layout and the shader's cumulative mix, tradeOf over every POI name of the bake plus a battery (accents, capitals, variants),
// then the registry replayed (register per tile, drop and re-register, nearest-24 lists at eye points, the 2 m gate).
//   clang++ -std=c++17 -O1 -ffp-contract=off -Iport/geo -Iport/tests port/tests/shop_interiors_test.cpp -o port/build/shop_interiors_test
//   port/build/shop_interiors_test cite-mini        (from the repo root; paris-centre too)
#include <cstdio>
#include <fstream>
#include "compare.hpp"
#include "shop_interiors.hpp"

using namespace geo;
namespace si = geo::shop_interiors;

int main(int argc, char** argv) {
  const std::string city = argc > 1 ? argv[1] : "cite-mini";
  const std::string gpath = std::getenv("GOLDEN") ? std::getenv("GOLDEN") : "port/golden/out/shop-interiors-" + city + ".jsonl";
  std::ifstream gf(gpath);
  if (!gf) { std::printf("FAIL no golden %s\n", gpath.c_str()); return 1; }
  std::string line;
  long checks = 0, bad = 0, names = 0, regs = 0, eyes = 0, gated = 0, lists = 0;
  auto fail = [&](const std::string& what, const std::string& d) { bad++; if (bad <= 10) std::printf("  FAIL %s: %s\n", what.c_str(), d.c_str()); };
  auto regionOf = [](const std::string& s) { return s == "paris" ? si::Region::Paris : si::Region::Sf; };
  si::Registry* reg = nullptr;
  std::unique_ptr<si::Registry> regOwner;
  std::array<double, si::SHOP_N * 4> arr{};
  while (std::getline(gf, line)) {
    if (line.empty()) continue;
    const Json g = Json::parse(line);
    if (g.has("kind")) {
      const std::string kind = g["kind"].s;
      if (kind == "mix") {
        const si::Region r = regionOf(g["region"].s);
        const si::Mix m = si::mixOf(r);
        Json cum = Json::array(); for (double d : m.cum) cum.push(Json(d));
        checks++; if (std::string d = jsonDiff(g["cum"], cum); !d.empty()) fail("mix cum " + g["region"].s, d);
        checks++; if (g["n"].n != m.tradeN || g["home0"].n != m.home0 || g["office"].n != m.office || g["hall0"].n != m.hall0) fail("mix scalars " + g["region"].s, "n/home0/office/hall0");
        Json em = Json::array(); for (double d : si::Registry::empty()) em.push(Json(d));
        checks++; if (std::string d = jsonDiff(g["empty"], em); !d.empty()) fail("empty list", d);
        const auto& tr = si::TRADES(r);
        checks++; if (g["trades"].a.size() != tr.size()) fail("trades", "count"); else for (size_t i = 0; i < tr.size(); i++) if (g["trades"].a[i].s != tr[i]) fail("trades", tr[i]);
        const auto& mw = si::TRADE_MIX(r);
        checks++; if (g["mixw"].a.size() != mw.size()) fail("mixw", "count"); else for (size_t i = 0; i < mw.size(); i++) if (g["mixw"].a[i].n != mw[i]) fail("mixw", std::to_string(i));
        for (size_t t = 0; t < tr.size(); t++) for (int f = 0; f < 2; f++) {
          const auto c = si::cellOf((int)t, f == 1);
          const Json& w = g["cells"].a[t * 2 + f];
          checks++; if (w["col"].type == Json::Num ? (w["col"].n != c.first || w["row"].n != c.second) : (w.a[0].n != c.first || w.a[1].n != c.second)) fail("cellOf", std::to_string(t));
        }
      } else if (kind == "trades") {
        const si::Region r = regionOf(g["region"].s);
        for (const Json& row : g["rows"].a) {
          checks++; names++;
          const int got = si::tradeOf(r, row.a[0].s, row.a[1].s);
          if ((double)got != row.a[2].n) fail("tradeOf " + g["region"].s, "\"" + row.a[0].s + "\" tag \"" + row.a[1].s + "\": want " + std::to_string((int)row.a[2].n) + " got " + std::to_string(got));
        }
      } else if (kind == "head") {
        regOwner.reset(new si::Registry(regionOf(g["region"].s))); reg = regOwner.get();
      }
      continue;
    }
    if (!reg) { fail("order", "op before head"); break; }
    const std::string op = g["op"].s;
    if (op == "reg") {
      for (const Json& f : g["fronts"].a) { reg->registerShopFront(g["tile"].s, f["x"].n, f["z"].n, f["name"].s, f["hw"].n, f["nx"].n, f["nz"].n, f["tag"].s); regs++; }
    } else if (op == "drop") reg->dropShopFronts(g["tile"].s);
    else if (op == "changed") reg->shopFrontsChanged();
    else if (op == "eye") {
      eyes++; checks++;
      const bool upd = reg->update(g["x"].n, g["z"].n, arr);
      if (g["arr"].type == Json::Null) { gated++; if (upd) fail("eye gate", "want gated (< 2 m, nothing changed)"); continue; }
      if (!upd) { fail("eye", "want a list, got gated"); continue; }
      Json a = Json::array(); for (double d : arr) a.push(Json(d));
      if (std::string d = jsonDiff(g["arr"], a); !d.empty()) fail("eye list at " + std::to_string(g["x"].n) + "," + std::to_string(g["z"].n), d);
      for (int i = 0; i < si::SHOP_N; i++) if (arr[i * 4 + 2] >= 0) lists++;
    }
  }
  std::printf("shop-interiors %s: %ld checks, %ld failed (%ld names, %ld fronts, %ld eyes of which %ld gated, %ld listed)\n", city.c_str(), checks, bad, names, regs, eyes, gated, lists);
  return bad || checks == 0 || eyes == 0 || lists == 0 ? 1 : 0;
}
