// pot_places.hpp — where potted plants stand beyond green_places.hpp and door_side.hpp: shop fronts, San Francisco's stoops, window sills, the ends of cafe terraces; and what no pot may stand in: a way, a door, a garage, a house.
// One worker, one tile: ready() + street() after the tile's houses (ride_port.cpp), sweep() and terrace() after its greens and terraces (terraces_port.cpp). tests/pots_test.cpp counts all of it.
#pragma once
#include "facade_fine.hpp"
#include "front_fences.hpp"
#include "pots.hpp"
namespace geo { namespace pots {
TUNE(double, PP_WAY, 0.12);          // m kept between a pot and the edge of any mapped way (streets, lanes, paths, steps)
TUNE(double, PP_WALK, 0.62);         // m either side of the middle of a mapped pavement
TUNE(double, PP_GATE, 0.10);         // of the Paris house doors: a pair beside it
TUNE(double, PP_DOOR, 1.15);         // m before a door that stay free
TUNE(double, PP_SHOP_PORTE, 0.34); TUNE(double, PP_SHOP_STOOP, 0.50);   // of the shop fronts: pots at their ends and piers
TUNE(double, PP_STOOP, 0.42);        // of San Francisco's stoops: small pots up one side
TUNE(double, PP_SILL_PORTE, 0.08); TUNE(double, PP_SILL_STOOP, 0.07); TUNE(double, PP_SILL_EACH, 0.6);   // of the walls: window boxes; of the windows of such a wall
TUNE(double, PP_SILL_TOP, 15);       // m over the street: no boxes above
TUNE(double, PP_TERRACE, 0.85);      // of the planters at the ends of cafe terraces: ours
struct Gate { double x, z, s, c, hw, deep; int what; };   // what: 0 door, 1 garage, 2 stoop or steps, 3 a shop's bay, 4 cellar
struct Keep { std::vector<fence::Way> ways; std::vector<std::vector<fence::Pt>> houses; std::vector<Gate> gates; std::vector<std::array<double, 3>> mine; int way = 0, gate = 0, house = 0, full = 0; };
inline Keep& keep() { static thread_local Keep k; return k; }
inline bool isPot(int k) { return (k >= fine::POT && k < fine::POT + fine::pot::POTS_N) || (k >= fine::GREEN + greens::PALM_POT && k <= fine::GREEN + greens::BOX_C); }
inline bool isGrown(int k) { return (k >= fine::PLANT && k < fine::PLANT + fine::pot::PLANTS_N) || (k >= fine::GREEN && k < fine::GREEN + greens::WEED); }
inline double reachOf(const fine::Mark& m) { if (m.kind < fine::POT) return m.kind == fine::GREEN + greens::BOX_A ? .5 * m.wide : .22; const auto& q = fine::pot::SHAPE[m.kind - fine::POT]; return std::max(q.half, q.r + .04) * m.wide; }
inline std::vector<Gate> gatesOf(const std::vector<fine::Mark>& ms) {
  std::vector<Gate> g; const auto add = [&](const fine::Mark& m, double hw, double deep, int w) { g.push_back({m.x, m.z, std::sin(m.yaw), std::cos(m.yaw), hw, deep, w}); };
  for (const auto& m : ms) if (m.kind >= fine::GARAGE_DOOR && m.kind < fine::GARAGE_DOOR + 8) add(m, 1.36 * m.wide, 2.4, 1); else if (m.kind == fine::PORTE) add(m, 1.2 * m.wide, PP_DOOR, 0); else if (m.kind == fine::FRONT_DOOR || m.kind == fine::FRONT_DOOR_GLASS) add(m, .55 * m.wide, PP_DOOR, 0);
    else if (m.kind == fine::DOOR_STEPS) add(m, .80, PP_DOOR, 2); else if (m.kind == fine::STOOP_WOOD || m.kind == fine::STOOP_IRON) add(m, .74, 2.4, 2); else if (m.kind == fine::CELLAR || m.kind == fine::CELLAR_GLASS) add(m, .30, .3, 4);
  return g;
}
inline bool inGate(const Gate& g, double x, double z, double r) { const double X = x - g.x, Z = z - g.z, u = X * g.c - Z * g.s, v = X * g.s + Z * g.c; return std::fabs(u) < g.hw + r && v > -.3 && v < g.deep + r; }
inline double offWays(const std::vector<fence::Way>& w, double x, double z) { fine::Mark m; m.x = x; m.z = z; m.wide = 0; return fence::wayOff(m, w); }
/** a mapped pavement beside a street: nobody rides there, it hugs the walls; only its middle stays free */
template <class E> bool beside(const E& e) { return e.foot && e.kind == "footway" && !e.inSquare && !e.park && !e.crossing; }
template <class Edges> std::vector<fence::Way> waysNear(const Edges& es) { std::vector<fence::Way> out; for (const auto& e : es) if (!e.bridge && (e.foot || !(e.tunnel || e.bore))) { std::vector<fence::Pt> q; for (const auto& o : unpackPoints(e.points)) q.push_back({o.x, o.z}); out.push_back({q, beside(e) ? e.width < 2.9 ? PP_WALK : std::min(e.width / 2, 1.2) : e.width / 2, 0.}); } return out; }
/** 0: it may stand there; 1 a way, 2 a door or garage, 3 a house, 4 another of these pots */
inline int bars(const Keep& k, double x, double z, double r, bool others) {
  if (offWays(k.ways, x, z) < r + PP_WAY) return 1; for (const Gate& g : k.gates) if (inGate(g, x, z, r * .8)) return 2; if (others) for (const auto& q : k.mine) if (std::hypot(q[0] - x, q[1] - z) < q[2] + r + .04) return 4;
  for (const auto& h : k.houses) if (std::hypot(h[0].x - x, h[0].z - z) < 150 && fence::within(h, {x, z})) return 3; return 0;
}
/** takes out every pot on the ground that stands where none may, and what grows in it. up: m over the ground from which it is a sill's or a balcony's */
template <class H> int sweep(std::vector<fine::Mark>& ms, const H& h, bool others) {
  Keep& k = keep(); struct B { double x, y, z, r; bool out; }; std::vector<B> all; int n = 0; for (const auto& m : ms) if (isPot(m.kind)) { const double r = reachOf(m); bool out = false; if (m.y < h(m.x, m.z) + 2.2) { const int w = bars(k, m.x, m.z, r, others); out = w > 0; if (w == 1) k.way++; else if (w == 2) k.gate++; else if (w == 3) k.house++; else if (w == 4) k.full++; } n += out; all.push_back({m.x, m.y, m.z, r, out}); }
  if (n) ms.erase(std::remove_if(ms.begin(), ms.end(), [&](const fine::Mark& m) { if (!isPot(m.kind) && !isGrown(m.kind)) return false; const B* b = nullptr; double d = 1e9; for (const B& q : all) { const double e = std::hypot(q.x - m.x, q.z - m.z) - (isPot(m.kind) ? 0 : q.r); if (std::fabs(q.y - m.y) < 1.3 && e < d) { d = e; b = &q; } } return b && b->out && d < .35; }), ms.end());
  return n;
}
/** after a tile's houses: its ways, houses and doors */
template <class City, class Edges> void ready(City& city, const std::string& key, const Edges& near, const door_side::Side& S) {
  Keep& k = keep(); k = Keep(); k.ways = waysNear(near); k.gates = gatesOf(S.marks); for (const auto& l : S.lows) for (const auto& c : l.shops) { const double m = (c[0] + c[1]) / 2; k.gates.push_back({l.ax + l.ux * m, l.az + l.uz * m, l.nx, l.nz, std::max(.45, std::min(.6, (c[1] - c[0]) / 2 - .45)), PP_DOOR, 3}); }
  const size_t comma = key.find(','); const double tx = std::strtod(key.c_str(), nullptr), tz = std::strtod(key.c_str() + comma + 1, nullptr);
  for (int j = -1; j <= 1; j++) for (int i = -1; i <= 1; i++) { const auto it = city.buildingsIn.find(tileKeyStr(tx + i, tz + j)); if (it == city.buildingsIn.end()) continue; for (const auto& b : it->second) { if (b.ring.size() < 6 || b.minHeight.value_or(0) > 2) continue; std::vector<fence::Pt> q; for (const auto& o : unpackPoints(b.ring)) q.push_back({o.x, o.z}); k.houses.push_back(std::move(q)); } }
}
/** where somebody waters them: no whole pair, row or wall of dead ones (lay() still lets a single one die) */
inline Set alive(Set s, bool classic) { if (s.plant == fine::pot::DEAD) s.plant = classic ? fine::pot::GERANIUM : fine::pot::ROSEMARY; return s; }
struct Laid { int shops = 0, stoops = 0, sills = 0; };
/** shop fronts, stoops and window sills. F: the tile's moulded parts (its windows), h: the ground */
template <class H> Laid street(std::vector<fine::Mark>& out, const door_side::Side& S, const facade_fine::Set* F, const H& h) {
  using namespace fine::pot; Laid n; Keep& k = keep(); const bool porte = S.porte; const auto say = [](double seed, int q) { return bay_houses::hash01(seed, 0x90700 + q); };
  for (const auto& l : S.lows) {   // a front of shop bays: something at its two ends, at one, or a small crowd by one pier
    if (l.shops.empty() || l.pave < 1.9) continue; const double seed = l.seed + std::floor(l.ax * 3) * 7 + std::floor(l.az * 3); if (say(seed, 1) > (porte ? PP_SHOP_PORTE : PP_SHOP_STOOP)) continue;
    Rnd r = seeded(l.ax, 1, l.az); std::vector<double> at; for (const auto& c : l.shops) for (double t : {c[0], c[1]}) { t = std::max(.32, std::min(l.len - .32, t)); if (at.empty() || t - at.back() > .5) at.push_back(t); }
    const double yaw = std::atan2(l.nx, l.nz); const Set s = alive(choose(S.classic, 0, r), S.classic); const double way = r();
    const auto stand = [&](double t, Set q, double o) { const double x = l.ax + l.ux * t + l.nx * o, z = l.az + l.uz * t + l.nz * o, R = std::max(SHAPE[q.pot].half, SHAPE[q.pot].r + .04) * q.k; if (t < R || t > l.len - R || bars(k, x, z, R, true)) return false; lay(out, q, x, h(x, z) + .15, z, yaw, r); k.mine.push_back({x, z, R}); n.shops++; return true; };
    if (way < .45) { stand(at.front(), s, .30); if (at.size() > 1) stand(at.back(), s, .30); }
    else if (way < .70) stand(at[(size_t)(r() * .999 * (double)at.size())], s, .30);
    else { const double t = r() < .5 ? at.front() : at.back(), d = t < l.len / 2 ? 1 : -1; stand(t, s, .30); for (int i = 1; i < 4; i++) { Set q = choose(S.classic, 0, r); if (SHAPE[q.pot].r > .21) q.k *= .6; else q.k *= .62 + .25 * r(); stand(t + d * (i == 2 ? .16 : .24 + .17 * i), q, i == 2 ? .68 : .25 + .1 * r()); } }
  }
  if (porte) for (const auto& m : S.marks) if (m.kind == fine::PORTE) {   // a clipped pair beside a house door
    Rnd r = seeded(m.x, 4, m.z); r(); r(); if (r() > PP_GATE) continue; const double u = r(), c = std::cos(m.yaw), s = std::sin(m.yaw); Set q = alive(choose(true, 0, r), true); if (u < .6) { q.pot = u < .3 ? ORANGERY : u < .45 ? ZINC_TALL : CLAY; q.plant = u < .2 ? BALL : u < .4 ? CONE : BAY; q.tint = u < .3 ? fine::Tint{.05, .085, .065} : fine::Tint{1, 1, 1}; }
    const double R = SHAPE[q.pot].r + .05; for (double e : {-1.0, 1.0}) { const double at = e * (1.2 * m.wide + R + .12), x = m.x + at * c + .30 * s, z = m.z - at * s + .30 * c; bool wall = false; for (const auto& hs : k.houses) if (std::hypot(hs[0].x - x, hs[0].z - z) < 150) wall |= fence::within(hs, {x + e * R * c - .7 * s, z - e * R * s - .7 * c}); if (!wall || bars(k, x, z, R, true)) continue; lay(out, q, x, h(x, z) + .15, z, m.yaw, r); k.mine.push_back({x, z, R}); n.shops++; } }
  if (!porte) for (const auto& m : S.marks) if (m.kind == fine::STOOP_WOOD || m.kind == fine::STOOP_IRON) {   // up one side of the flight, on every other step (furniture_fine3.hpp stoop: eight of .17 by .19)
    Rnd r = seeded(m.x, 2, m.z); for (int i = 0; i < 4; i++) r(); if (r() > PP_STOOP) continue; const double side = r() < .5 ? -1 : 1, c = std::cos(m.yaw), s = std::sin(m.yaw); const int from = (int)(r() * 2.9), step = r() < .5 ? 1 : 2; const Set one = alive(choose(false, 0, r), false); const bool same = r() < .5;
    for (int q = from, j = 0; q < 7 && j < 4; q += step, j++) { Set p = same ? one : choose(false, 0, r); if (p.pot == BARREL || p.pot == CONCRETE_BOWL || p.pot == CONCRETE_CUBE || p.pot == TIN) p.pot = j % 2 ? GLAZE_BULB : CLAY; p.k = std::min(.62, .105 / (SHAPE[p.pot].r + .02)); const double u = side * .47, v = .42 + .19 * (7 - q) - .10; lay(out, p, m.x + u * c + v * s, m.y + 1.36 * (q + 1) / 8, m.z - u * s + v * c, m.yaw, r); n.stoops++; }
  }
  if (F) { std::vector<char> on(F->walls.size(), 0); std::vector<Set> set(F->walls.size()); for (size_t i = 0; i < F->walls.size(); i++) { const auto& w = F->walls[i]; Rnd r = seeded(w.ax, 3, w.az); r(); r(); if (w.len > 2.5 && r() < (porte ? PP_SILL_PORTE : PP_SILL_STOOP)) { on[i] = 1; set[i] = alive(choose(S.classic, 2, r), S.classic); } }
    for (const auto& cell : F->cells) for (const auto& p : cell.p) if ((p.flags & facade_fine::SILL) && on[p.wall] && (p.kind == facade_fine::WINDOW || p.kind == facade_fine::PANEL || p.kind == facade_fine::FRAME)) {
      const auto& w = F->walls[p.wall]; const double y = p.kind == facade_fine::PANEL ? p.y1 : p.y0, m = (p.x0 + p.x1) / 2, wide = p.x1 - p.x0; if (y < 2.4 || y > PP_SILL_TOP || wide < .7 || wide > 3) continue;
      const double x = w.ax + w.ux * m + w.nx * .10, z = w.az + w.uz * m + w.nz * .10; Rnd r = seeded(x, y, z); r(); if (r() > PP_SILL_EACH || w.base + y < h(x, z) + 2.4) continue; const int c = wide > 1.6 ? 2 : 1; Set q = set[p.wall]; q.k = std::min(1.0, wide / c / .80);
      for (int i = 0; i < c; i++) { const double t = (i - (c - 1) / 2.) * .76 * q.k; lay(out, q, x + w.ux * t, w.base + y + .01, z + w.uz * t, std::atan2(w.nx, w.nz), r); n.sills++; } } }
  return n;
}
/** the planters at the two ends of a cafe's terrace become a pair of ours */
inline int terrace(std::vector<fine::Mark>& ms, bool classic) {
  std::vector<fine::Mark> add; Done d; int n = 0; for (auto& m : ms) if (m.kind >= fine::PLANTER && m.kind < fine::PLANTER + 4) { Rnd g = seeded(std::floor(m.x / 9) * 9, 5, std::floor(m.z / 9) * 9); if (g() > PP_TERRACE) continue; Rnd r = seeded(m.x, m.y, m.z);
    using namespace fine::pot; Set s = pairOf(d, classic, 0, m.x, m.y, m.z, m.yaw, r); if (classic) { const double u = seeded(std::floor(m.x / 9) * 9, 6, std::floor(m.z / 9) * 9)(); if (u < .5) { s.pot = ORANGERY; s.plant = u < .2 ? BALL : u < .35 ? BAY : OLIVE; s.tint = u < .25 ? fine::Tint{.05, .085, .065} : fine::Tint{.05, .055, .06}; } }
    s = alive(s, classic); const size_t from = add.size(); lay(add, s, m.x, m.y, m.z, m.yaw, r); for (size_t i = from; i < add.size(); i++) if (add[i].kind == fine::PLANT + DEAD) add[i].kind = fine::PLANT + s.plant; m.kind = -1; n++; }
  ms.erase(std::remove_if(ms.begin(), ms.end(), [](const fine::Mark& q) { return q.kind == -1; }), ms.end()); ms.insert(ms.end(), add.begin(), add.end()); return n;
}
} }  // namespace geo::pots
