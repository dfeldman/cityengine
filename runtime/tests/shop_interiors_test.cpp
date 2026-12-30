// shop interiors test: runtime/geo/shop_interiors.hpp (render/shop-interiors.ts + shop-interiors-layout.ts) against golden/out/shop-interiors-<city>.jsonl
// (golden/shop-interiors.ts): the layout and the shader's cumulative mix, tradeOf over every POI name of the bake plus a battery (accents, capitals, variants),
// then the registry replayed (register per tile, drop and re-register, nearest-24 lists at eye points, the 2 m gate).
//   clang++ -std=c++17 -O1 -ffp-contract=off -Iruntime/base -Iruntime/geo -Iruntime/tests runtime/tests/shop_interiors_test.cpp -o runtime/build/shop_interiors_test
//   runtime/build/shop_interiors_test cite-mini        (from the repo root; paris-centre too)
#include <cstdio>
#include <fstream>
#include <memory>
#include <set>
#include "compare.hpp"
#include "golden.hpp"
#include "room_slots.hpp"
#include "shop_interiors.hpp"

using namespace geo;
namespace si = geo::shop_interiors;

// the photographed rooms (shop_rooms.hpp, no golden: ours): every trade finds a room in its city, names steer, the draw is fair and never a flat or a hall
static long roomChecks(long& bad) {
  long n = 0; const auto check = [&](bool ok, const std::string& what) { n++; if (!ok && ++bad <= 20) std::printf("  FAIL rooms: %s\n", what.c_str()); };
  for (const si::Region r : {si::Region::French, si::Region::American}) {
    const std::string c = si::regionName(r); const int N = si::roomCount((int)r); std::vector<int> seen((size_t)std::max(N, 1), 0);
    if (!N) { std::printf("  (%s has no rooms yet)\n", c.c_str()); continue; }
    int at = 0; for (const auto& run : si::roomRuns((int)r)) { check(run.first == at && run.count > 0, c + " runs are in order at " + run.kind); at += run.count; }
    for (const std::string& t : si::TRADES(r)) {
      check(!si::kindsOf(r, t).empty(), c + " kinds of " + t); for (const auto& o : si::kindsOf(r, t)) check(si::roomsOf((int)r, o.kind).second > 0, c + " has a " + o.kind);
      for (int i = 0; i < 400; i++) { const int q = si::roomFor(r, si::indexOf(r, t), "Chez " + std::to_string(i), i * 7.3, i * -3.1); check(q >= 0 && q < N, c + " room in range"); if (q >= 0 && q < N) seen[(size_t)q]++; check(q == si::roomFor(r, si::indexOf(r, t), "Chez " + std::to_string(i), i * 7.3, i * -3.1), "same shop, same room"); }
    }
    const si::Groups g = si::groupsOf(r); check(g.homes > 0 && g.desks > 0 && g.halls > 0, c + " has flats, offices, halls");
    const auto pick = si::pickTable(r); std::set<int> drawn(pick.begin(), pick.end());
    for (int q : pick) check(q >= 0 && q < N && !(q >= g.home0 && q < g.home0 + g.homes) && !(q >= g.hall0 && q < g.hall0 + g.halls), c + " the draw is of shops");
    int unused = 0; for (int q = 0; q < N; q++) if (!seen[(size_t)q]) {   // (upper floors and halls take theirs by group, in the shader)
      const auto in = [&](int a, int k) { return q >= a && q < a + k; }; const bool group = in(g.home0, g.homes) || in(g.desk0, g.desks) || in(g.hall0, g.halls); bool kind = false;   // (some rooms only a name or the map's word opens: a theatre, a mall, a hairdresser: roomFor(.., kind))
      for (const auto& T : si::TRADES(r)) for (const auto& o : si::kindsOf(r, T)) { const auto k = si::roomsOf((int)r, o.kind); kind = kind || in(k.first, k.second); }
      for (const auto& sl : room_slots::setOf((int)r).slots) kind = kind || sl.room == q;   // (halls and rooms upstairs)
      for (const char* k : {"hotelbar", "cocktail", "dive", "sportsbar", "winebar", "dimsum", "sushi", "whitecloth", "inn", "butcher", "fastfood", "sandwich"}) { const auto w = si::roomsOf((int)r, k); kind = kind || in(w.first, w.second); }   // (by name: refined())
      unused += !group && !kind; std::printf("  %s room %d: not by a trade%s\n", c.c_str(), q, group ? ", by its group" : kind ? ", by its kind" : ""); }
     std::printf("  %s: %d rooms, %d never chosen, %zu in the nameless draw\n", c.c_str(), N, unused, drawn.size()); check(unused == 0, c + " every room is used");
    const auto kindAt = [&](int q) { for (const auto& run : si::roomRuns((int)r)) if (q >= run.first && q < run.first + run.count) return std::string(run.kind); return std::string(); };
    const std::vector<std::array<std::string, 3>> named = r == si::Region::French ? std::vector<std::array<std::string, 3>>{{"boutique", "Coiffure Élégance", "hair"}, {"epicerie", "Boucherie du Marché", "butcher"}, {"epicerie", "Fromagerie Laurent", "cheese"}, {"epicerie", "Poissonnerie", "fish"}, {"mode", "Chaussures Léon", "shoes"}, {"mode", "Bijouterie d'Or", "jewels"}, {"boutique", "Pressing Rapide", "laundry"}}
                                                                                 : std::vector<std::array<std::string, 3>>{{"boutique", "Mission Barber", "hair"}, {"coffee", "Boba Time", "boba"}, {"boutique", "Valencia Vintage", "thrift"}, {"books", "Vinyl Records", "records"}, {"corner", "Hill Meat Co", "butcher"}};
    if (r == si::Region::American) for (const auto& q : std::vector<std::array<std::string, 4>>{{"bar", "bar", "Hayes Wine Cellar", "winebar"}, {"bar", "bar", "Geary Sports Grill", "sportsbar"}, {"bar", "bar", "The Velvet Lounge", "cocktail"}, {"bar", "bar", "Old Anchor Tavern", "dive"},
      {"chinese", "", "Tanuki Sushi", "sushi"}, {"chinese", "", "Jade Dim Sum", "dimsum"}, {"diner", "restaurant", "Chez Lucien", "whitecloth"}, {"hall-lobby", "", "The Andrews Hotel", "inn"}}) if (si::roomsOf(1, q[3]).second) for (int turn : {-1, 0, 7})
      check(kindAt(si::roomFor(r, si::indexOf(r, q[0]), q[2], 5, 9, q[1], turn)) == q[3], c + " \"" + q[2] + "\" is a " + q[3]);
    { const std::string food = r == si::Region::French ? "restaurant" : "diner"; for (const char* said : {"", "restaurant"}) for (int turn : {-1, 0, 7}) {   // trays, never tablecloths; and nobody else among the trays
        const auto got = [&](const std::string& name) { return kindAt(si::roomFor(r, si::indexOf(r, food), name, 5, 9, said, turn)); };
        for (const char* n : {"McDonald's", "Burger King", "KFC", "Döner Kebab", "Restauration rapide"}) check(got(n) == "fastfood", c + " \"" + n + "\" is fast food, got " + got(n));
        for (const char* n : {"Subway", "Sandwicherie"}) check(got(n) == "sandwich", c + " \"" + n + "\" is a sandwich counter, got " + got(n));
        for (const char* n : {"Chez Lucien", "Le Quick Step", "La Tour d'Argent", "The House Table", "Restaurant"}) check(got(n) != "fastfood" && got(n) != "sandwich", c + " \"" + n + "\" is no fast food"); }
      for (int i = 0; i < 400; i++) { const std::string k = kindAt(si::roomFor(r, si::indexOf(r, food), "Chez " + std::to_string(i), i * 7.3, i * -3.1)); check(k != "fastfood" && k != "sandwich", c + " a plain restaurant has no trays"); }
      check(kindAt(si::roomFor(r, si::indexOf(r, "boutique"), "Quick Shoes", 5, 9)) != "fastfood", c + " a shoe shop is none"); }
    for (const auto& q : named) if (si::roomsOf((int)r, q[2]).second) check(kindAt(si::roomFor(r, si::indexOf(r, q[0]), q[1], 5, 9)) == q[2], c + " \"" + q[1] + "\" is a " + q[2] + ", got " + kindAt(si::roomFor(r, si::indexOf(r, q[0]), q[1], 5, 9)));
  }
  return n;
}

int main(int argc, char** argv) {
  const std::string city = argc > 1 ? argv[1] : "cite-mini";
  const std::string gpath = std::getenv("GOLDEN") ? std::getenv("GOLDEN") : "runtime/tests/golden/shop-interiors-" + city + ".jsonl";
  golden::Lines gf(gpath);
  if (!gf) { std::printf("FAIL no golden %s\n", gpath.c_str()); return 1; }
  std::string line;
  const auto spoken = [](const char* lang) {   // the names of a language, as its file has them
    std::ifstream f(std::string("runtime/data/languages/") + lang + "/room-names.json");
    std::string text((std::istreambuf_iterator<char>(f)), {});
    geo::words::ThingWords t; parse(t.rooms, geo::Json::parse(text)); return t;
  };
  const geo::words::ThingWords french = spoken("fr"), english = spoken("en");
  const auto regionOf = [&](const std::string& s) {   // and from now on the names are that language's
    const bool paris = s == "paris"; geo::words::speak(paris ? french : english);
    return paris ? si::Region::French : si::Region::American;
  };
  long checks = 0, bad = 0, names = 0, regs = 0, eyes = 0, gated = 0, lists = 0;
  auto fail = [&](const std::string& what, const std::string& d) { bad++; if (bad <= 10) std::printf("  FAIL %s: %s\n", what.c_str(), d.c_str()); };

  si::Registry* reg = nullptr;
  std::unique_ptr<si::Registry> regOwner;
  std::array<double, si::SHOP_N * 4> arr{};
  while (gf.next(line)) {
    if (line.empty()) continue;
    const Json& g = gf.rec(line);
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
  checks += roomChecks(bad);
  std::printf("shop-interiors %s: %ld checks, %ld failed (%ld names, %ld fronts, %ld eyes of which %ld gated, %ld listed)\n", city.c_str(), checks, bad, names, regs, eyes, gated, lists);
  return bad || checks == 0 || (regs && (eyes == 0 || lists == 0)) ? 1 : 0;
}
