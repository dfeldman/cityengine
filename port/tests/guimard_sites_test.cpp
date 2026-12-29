// guimard_sites test: port/geo/guimard_sites.hpp (render/paris/guimard-sites.ts GUIMARD_SITES, GUIMARD_EDICULES, guimardTest) against golden/out/guimard-sites-<city>.jsonl
// (golden/guimard_sites.ts): the 86 sites projected, and every metro furniture point of the city plus probes at 19.9/20.1 and 7.9/8.1 m round each site, through both tests.
//   clang++ -std=c++17 -O1 -ffp-contract=off -Iport/base -Iport/geo -Iport/tests port/tests/guimard_sites_test.cpp -o port/build/guimard_sites_test && port/build/guimard_sites_test paris-centre
#include <cstdio>
#include <fstream>
#include "compare.hpp"
#include "guimard_sites.hpp"
#include "jsnum.hpp"

using namespace geo;

int main(int argc, char** argv) {
  const std::string city = argc > 1 ? argv[1] : "paris-centre";
  std::ifstream f(std::getenv("GOLDEN") ? std::getenv("GOLDEN") : "port/golden/out/guimard-sites-" + city + ".jsonl");
  if (!f) { std::printf("FAIL no golden\n"); return 1; }
  std::string line; std::getline(f, line);
  const Json g = Json::parse(line);
  const Projection proj({g["origin"]["lat"].n, g["origin"]["lon"].n});
  long checks = 0, bad = 0, yes = 0, edi = 0;
  auto fail = [&](const std::string& w) { bad++; if (bad <= 8) std::printf("  FAIL %s\n", w.c_str()); };
  checks++; if ((double)guimard::GUIMARD_SITES().size() != g["nSites"].n) fail("nSites");
  checks++; if ((double)guimard::GUIMARD_EDICULES().size() != g["nEdicules"].n) fail("nEdicules");
  for (size_t i = 0; i < g["sites"].a.size(); i++) {
    const Point p = proj.toLocal({guimard::GUIMARD_SITES()[i].first, guimard::GUIMARD_SITES()[i].second});
    checks += 2;
    if (!numEq(g["sites"].a[i].a[0].n, p.x, 1e-9) || !numEq(g["sites"].a[i].a[1].n, p.z, 1e-9)) fail("site " + std::to_string(i));
  }
  const auto gt = guimard::guimardTest(proj), et = guimard::guimardTest(proj, 8, guimard::GUIMARD_EDICULES());
  for (const Json& q : g["entrances"].a) {
    const double x = q.a[0].n, z = q.a[1].n;
    checks += 2;
    const bool a = gt(x, z), b = et(x, z);
    yes += a; edi += b;
    if (a != (q.a[2].n != 0)) fail("guimard " + jsNumberToString(x) + "," + jsNumberToString(z));
    if (b != (q.a[3].n != 0)) fail("edicule " + jsNumberToString(x) + "," + jsNumberToString(z));
  }
  std::printf("guimard_sites %s: %ld checks, %zu points, %ld guimard, %ld edicule, %ld mismatches\n", city.c_str(), checks, g["entrances"].a.size(), yes, edi, bad);
  return bad || yes == 0 ? 1 : 0;
}
