// open_ground_test — the port's own rules for steep ground (grade.hpp BLEND_*, OPEN_CUTS; commit 85f828d1), which the tests against the TypeScript switch off (ts_ground.hpp):
//   1. blend(): between the levels it is given, its own level when they are close, blind to one over BLEND_MOST away;
//   2. on sf-mini's streets bare ground put over the level is cut down to it (openAt: not under OPEN_FROM, not over OPEN_DEEP), and nowhere is the ground higher than without the rules by more than BLEND_MOST.
#include <cstdio>
#include "city_data.hpp"
#include "tile_full.hpp"
#include "game/map_graph.hpp"
#include "ts_ground.hpp"
using namespace geo;
int main() {
  int fails = 0; auto bad = [&](const char* m, double a, double b) { if (fails++ < 8) std::printf("FAIL %s %.3f %.3f\n", m, a, b); };
  using G = std::decay_t<decltype(std::declval<CityData&>().grade)>; std::array<std::array<double, 2>, 12> by{};
  for (int k = 0; k <= 40; k++) for (double w : {.05, .5, 1.}) { const double d = k * .1; by[0] = {10, .5}; by[1] = {10 + d, w}; const double q = G::blend(10, by, 2); if (q < 10 - 1e-9 || q > 10 + d + 1e-9) bad("blend outside its levels", d, q); if ((d <= BLEND_FROM || d > BLEND_MOST) && q != 10) bad("blend where it must not", d, q); }
  by[0] = {10, .5}; by[1] = {11, .5}; if (std::fabs(G::blend(10, by, 2) - 10.5) > 1e-9 || std::fabs(G::blend(11, by, 2) - 10.5) > 1e-9) bad("the middle between two is not one level", G::blend(10, by, 2), G::blend(11, by, 2));
  long n = 0, asked = 0, cut = 0; std::vector<double> was;
  for (int on = 0; on < 2; on++) { if (on) tune::apply({}); else tsGround(); CityData cd; TilePrep tp; tp.install(cd, ".", "sf-mini"); cd.load(".", "sf-mini", 0, 0, 60); ride::RideGraph map = game::mapGraph(cd.tiles); size_t i = 0;
    for (auto& e : map.edgeList) { if (e.foot || e.bore || e.layer.value_or(0) != 0 || e.points.size() < 2) continue; const Point &a = e.points[e.points.size() / 2 - 1], &b = e.points[e.points.size() / 2]; const double len = std::max(1e-6, std::hypot(a.x - b.x, a.z - b.z)); for (double off : {-.35, 0., .35}) { const double q = off * e.width / len, x = (a.x + b.x) / 2 + (b.z - a.z) * q, z = (a.z + b.z) / 2 - (b.x - a.x) * q; const auto g = cd.grade.at(x, z); if (!g) { if (!on) was.push_back(1e9); i++; continue; }
      const double h = cd.terrain->heightAt(x, z); if (on) if (const auto top = cd.grade.deckAt(x, z); !top || *top <= *g + OPEN_UNDER) { asked++; for (double up : {.1, .25, .6, 1., 2.5, 7.9, 8.2}) { const double r = cd.grade.openAt(x, z, *g + up), want = up <= OPEN_FROM || up > OPEN_DEEP ? *g + up : up >= OPEN_FULL ? *g : r; if (std::fabs(r - want) > 1e-6 || r < *g - 1e-6 || r > *g + up + 1e-6) bad("ground over an open street", up, r - *g); } } if (!on) was.push_back(h), n++; else if (was[i] < 1e8) { if (h > was[i] + BLEND_MOST + .05) bad("ground higher than before", h, was[i]); cut += h < was[i] - .05; } i++; } } }
  std::printf("open ground: %ld places, %ld asked with ground over them, %ld run lower into their neighbour\n", n, asked, cut);
  if (!cut || asked * 2 < n) bad("too little tested", asked, cut); std::puts(fails ? "FAIL" : "PASS"); return fails != 0;
}
