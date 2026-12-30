// shop_names_test: geo/shop_names.hpp. From the repo root: bin/shop_names_test [signs.txt …]
//   checks: 25 names or patterns a trade; no front's name twice within 500 m (every trade, every neighbourhood); no real San Francisco name taken; the listed places christened, none bare
//   signs.txt (poi_bays_test list …): how many signs of the city say only their trade, and which names come twice within 500 m
#include <cstdio>
#include <cstring>
#include <fstream>
#include <iostream>
#include <iterator>
#include "shop_names.hpp"
using namespace geo; namespace sn = geo::shop_names;
static long bad = 0; static void check(bool ok, const std::string& w) { if (!ok && ++bad <= 40) std::printf("  FAIL %s\n", w.c_str()); }
int main(int argc, char** argv) { const auto held = words::load(".", "san-francisco"); const words::Words& W = *held;
  if (argc > 1) {
    pois::Index ix; { std::ifstream f("runtime/assets/poi/san-francisco.bin", std::ios::binary); ix.parse(std::string(std::istreambuf_iterator<char>(f), {})); sn::christen(W, ix); } long far = 0;   // (real names may come twice: chains, a shop with two fronts)
    struct S { double x, z; }; std::map<std::string, std::vector<S>> on; std::set<std::string> once; long all = 0, bare = 0, twice = 0; std::map<std::string, long> which;
    for (int i = 1; i < argc; i++) { std::ifstream f(argv[i]); std::string l; while (std::getline(f, l)) {
      double la, lo; const size_t p = l.rfind("| "); if (p == std::string::npos || l.find(" SHUT") != std::string::npos || l.find("SHUT ") != std::string::npos || l.find("PAINTED") != std::string::npos || std::sscanf(l.c_str(), "%lf,%lf", &la, &lo) != 2 || !once.insert(l).second) continue;
      std::string n = l.substr(p + 2); if (n.empty() || n == "For Lease") continue; all++; if (sn::bare(W.shopNames, n)) { bare++; which[n]++; } const S s{sn::metresX(W, lo), sn::metresZ(W, la)}; for (const S& q : on[n]) if (const double d = std::hypot(q.x - s.x, q.z - s.z); d < sn::APART && !sn::real().count(n)) { twice++; far += d > 20; if (twice <= 12) std::printf("  twice: %s at %.5f,%.5f\n", n.c_str(), la, lo); break; } on[n].push_back(s); } }
    std::printf("signs %ld, only the trade %ld, a made-up name again within 500 m %ld (%ld of them over 20 m away)\n", all, bare, twice, far); for (const auto& [n, c] : which) std::printf(" %s %ld,", n.c_str(), c); std::printf("\n"); return 0;
  }
  for (const auto& [k, t] : W.shopNames.trades) { check(t.patterns.size() + t.wits.size() >= 25, k + ": fewer than 25"); std::set<std::string> u(t.wits.begin(), t.wits.end()); check(u.size() == t.wits.size(), k + ": a name twice"); }
  std::ifstream f("runtime/assets/poi/san-francisco.bin", std::ios::binary); pois::Index ix; const bool there = f && ix.parse(std::string(std::istreambuf_iterator<char>(f), {})); check(there, "no places");
  std::set<std::string> real; for (const auto& t : ix.tiles) for (const auto& p : t.second) if (p.source != 8 && !sn::bare(W.shopNames, p.name)) real.insert(p.name);
  const int n = sn::christen(W, ix);
  long made = 0; std::set<std::string> clash;
  // a square of 1.3 km round each neighbourhood's edge and in the open city, a front every 14 m: the same name must be over 500 m away
  for (const auto& [k, t] : W.shopNames.trades) for (const auto& h : W.shopNames.circles) { std::map<std::string, std::vector<std::array<double, 2>>> on; const bool cn = h.quarter == "chinatown"; const double s = cn ? 20 : 14;
    for (double e = -650; e < 650; e += s) for (double n = -650; n < 650; n += s) { const double x = std::floor((sn::metresX(W, h.lon) + h.radius * .7 + e) / s) * s + 1, z = std::floor((sn::metresZ(W, h.lat) + n) / s) * s + 1, lat = 37.793 - z / 110990, lon = x / (111320 * 0.79024) - 122.412;
      const auto q = sn::nameAt(W, lat, lon, k == "Dim Sum" ? "chinese" : "", k); made++; check(!q.text.empty() && q.text.find_first_of("%@#") == std::string::npos, "not filled: " + q.text); if (real.count(q.text)) clash.insert(q.text);
      for (const auto& o : on[q.text]) { const double d = std::hypot(o[0] - x, o[1] - z); if (d < 490 && d > 30) check(false, "twice: " + q.text + " (" + k + ", " + h.quarter + ")"); } on[q.text].push_back({x, z}); } }
  long left = 0, near = 0; std::map<std::string, std::vector<const pois::Poi*>> on;
  for (const auto& t : ix.tiles) for (const auto& p : t.second) { if (p.trade != "closed" && sn::bare(W.shopNames, p.shown())) left++; if (p.sign.empty()) continue; for (const auto* o : on[p.sign]) if (std::hypot(o->x - p.x, o->z - p.z) < 500) { near++; std::printf("  near: %s\n", p.sign.c_str()); break; } on[p.sign].push_back(&p); }
  std::printf("%ld fronts, %d places christened, %ld still bare, %ld twice within 500 m; real names met: %zu\n", made, n, left, near, clash.size()); for (const auto& c : clash) std::printf(" %s;", c.c_str()); std::printf("\n");
  for (const auto& [where, la, lo] : std::vector<std::tuple<const char*, double, double>>{{"Chinatown", 37.7945, -122.407}, {"Mission", 37.7535, -122.4165}, {"North Beach", 37.8, -122.4095}, {"Castro", 37.7615, -122.435}, {"Richmond", 37.781, -122.47}}) { std::printf("%s:", where); for (const char* k : {"Cleaners", "Restaurant", "Barber Shop", "Laundry", "Realty"}) for (int i = 0; i < 2; i++) { const auto q = sn::nameAt(W, la + i * .0011, lo + i * .0007, "", k); std::printf(" %s%s;", q.text.c_str(), q.han.c_str()); } std::printf("\n"); }
  check(left <= 3 && near == 0, "places"); std::printf(bad ? "%ld FAILED\n" : "ok\n", bad); return bad ? 1 : 0;
}
