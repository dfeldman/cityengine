// door_side.hpp — PORT-ONLY: what stands and hangs at the foot of an ordinary house front, left as marks (furniture_marks.hpp) for godot/src/furniture_port.cpp while a tile's houses are built (SIDE set):
// the door itself (two leaves of a Paris carriage door, a panelled front door up its steps in San Francisco), its number, bell plate, lamp, letter box, scraper and guard stones, pots beside it; along the
// wall the rain pipe, meter boxes and hatches, cellar windows. Feet at the ground in front of the wall (wallGround), nothing in a shop's stretch, nothing where the hill buries the wall.
#pragma once
#include <array>
#include <map>
#include <string>
#include "fences.hpp"
#include "facade.hpp"
#include "furniture_marks.hpp"
#include "tune.hpp"

namespace geo {
namespace door_side {
/** a San Francisco front with a door of its own, kept for the boards beside it (front_fences.hpp) */
struct Front { double ax, az, ux, uz, nx, nz, len, seed; };
struct Low { double ax, az, ux, uz, nx, nz, len, pave, seed; std::vector<std::array<double, 2>> shops; };   // a wall with shop bays: from, to (pot_places.hpp)
struct Side { std::vector<fine::Mark> marks; bool porte = true, classic = true; std::vector<Front> fronts; std::vector<Low> lows; std::function<double(double, double)> off; };   // off: m to the edge of the nearest mapped way (front_fences.hpp)
/** a test's count of what became of each front: by style and ground storey: [0] fronts, [1] no door of its own, [2] too short, [3] pavement too narrow, [4] left out by the dice, [5] no room beside door and garage, [6] tight iron at the wall, [7] front garden; [8..] pavement under 1.8, 2.2, 2.6, 3.3, over */
inline thread_local std::map<std::string, std::array<int, 13>>* FRONT_LOG = nullptr;
inline thread_local Side* SIDE = nullptr;
using Seen = std::function<void(const WallPlan&, const FacadePlan&, int foot, int street, double ax, double az, double nx, double nz, double ux, double uz, double len, double baseY, double seed, size_t marks0)>; inline Seen SEEN;   // tests only: each wall as built; street 0 none, 1 an alley, 2 a real one
inline thread_local bool PLINTH_UNDER = false;
struct Collect { explicit Collect(Side* s) { SIDE = s; } ~Collect() { SIDE = nullptr; } };
TUNE(double, FRONT_FREE, 1.8); TUNE(double, FRONT_DEEP, 1.4); TUNE(double, FRONT_SHARE, 0.8); TUNE(double, FRONT_STUCCO, 0.5);   // front gardens, San Francisco, m: what stays free of the pavement, how deep one is at most; share of the fronts with room (times FENCE_DENSITY)
TUNE(double, FRONT_GARDEN, 0.8); TUNE(double, FRONT_TIGHT, 0.2); TUNE(double, FRONT_TIGHT_TALL, 0.8); TUNE(double, FRONT_RUN, 0.6);   // m: from this depth a garden fence or pickets, else low iron this far from the wall, its height (share of the area fence's), the shortest piece
TUNE(double, DS_KERB, 0.15);        // m: a pavement over the ground
TUNE(double, DS_PIPE, 0.75); TUNE(double, DS_CELLAR, 0.45); TUNE(double, DS_HATCH, 0.40); TUNE(double, DS_METER, 0.65); TUNE(double, DS_LAMP, 0.30); TUNE(double, DS_POTS, 0.16); TUNE(double, DS_SCRAPER, 0.25); TUNE(double, DS_BOX, 0.60);   // how many fronts have one
TUNE(double, DS_LAMP_STOOP, 0.95); TUNE(double, DS_LAMP_PAIR, 0.4); TUNE(double, DS_BOX_STOOP, 0.92);   // San Francisco: doors with a lamp, those of them with two, doors with a letter box (the others have a slot)
TUNE(double, DS_BARE, 4.4);   // m of street wall without anything on it
TUNE(double, DS_STEP_PAVE, 1.7); TUNE(double, DS_STOOP_PAVE, 3.3); TUNE(double, DS_STOOP, 1.36); TUNE(double, DS_STEEP, 0.35);   // m: the pavement a flight of steps needs, its landing, how much a front's ground may fall over a door's width
inline const std::vector<fine::Tint> HAUSSMANN_DOORS{{.075, .15, .12}, {.085, .12, .22}, {.24, .06, .06}, {.21, .13, .07}, {.065, .065, .07}, {.30, .19, .10}, {.19, .24, .28}, {.36, .35, .31}};
inline const std::vector<fine::Tint> BAY_DOORS{{.42, .08, .06}, {.07, .18, .16}, {.08, .11, .24}, {.30, .17, .08}, {.07, .07, .075}, {.70, .67, .58}, {.52, .33, .06}, {.24, .30, .22}};
// garage doors: whites and creams, then the colours of sun-bleached paint and stained wood; none near black
inline const std::vector<fine::Tint> GARAGES{{.72, .70, .65}, {.68, .64, .54}, {.60, .59, .56}, {.70, .68, .62}, {.44, .43, .40}, {.55, .48, .37}, {.36, .23, .13}, {.27, .16, .09}, {.33, .39, .32}, {.30, .37, .42}, {.40, .17, .12}, {.21, .27, .24}, {.50, .40, .31}, {.23, .25, .28}};
inline const std::vector<fine::Tint> BOXES{{.05, .05, .055}, {.45, .07, .05}, {.10, .15, .28}, {.62, .61, .57}, {.12, .20, .13}};
/** a: the wall's start, (ux, uz) along it, (nx, nz) out of it. pave: the pavement's breadth */
inline void wall(const WallPlan& w, const FacadePlan& plan, double seed, double ax, double az, double ux, double uz, double nx, double nz, double len, double baseY, double pave, const std::function<double(double, double)>& ground) {
  if (!SIDE || w.cells.empty() || len < (SIDE->porte ? 3.5 : 2.6) || plan.storeys.empty() || plan.storeys[0].kind != "ground" || plan.storeys[0].y0 > 0.5) return;
  Side& S = *SIDE; const bool porte = S.porte; const double yaw = std::atan2(nx, nz), y1 = plan.storeys[0].y1; Rng r = rng(jsXor(seed, 0x51de)); struct Gap { double a, b; }; std::vector<Gap> taken;
  const auto foot = [&](double t) { return std::max(baseY, (ground ? ground(ax + ux * t + nx * .5, az + uz * t + nz * .5) : baseY) + DS_KERB); };
  const auto free_ = [&](double t, double h) { if (t < h + .05 || t > len - h - .05) return false; for (const Gap& g : taken) if (t + h > g.a && t - h < g.b) return false; return true; };
  const auto put = [&](int kind, double t, double y, double out, fine::Tint a = {1, 1, 1}, fine::Tint b = {1, 1, 1}, double tall = 1, double wide = 1) { S.marks.push_back({kind, ax + ux * t + nx * out, y, az + uz * t + nz * out, yaw, a, b, tall, wide}); };
  const auto one = [&](const std::vector<fine::Tint>& v) { return v[(size_t)std::floor(r() * (double)v.size())]; };
  for (const auto& s : w.spans) taken.push_back({s.t0 - .15, s.t1 + .15});
  const auto buried = [&] { for (const Cell& c : w.cells) if (c.element == "buried" && c.y0 < .5 && c.y1 > .5) taken.push_back({c.x0, c.x1}); };   // (after a San Francisco house's own door: that one stands at the pavement, however the street climbs, while the storey leaves it the height)
  if (porte || (plan.ground != "garage" && plan.ground != "stoop" && plan.ground != "recessed")) buried();
  const auto buriedAt = [&](double t, double h) { return std::fabs(foot(t - h) - foot(t + h)) > DS_STEEP; };   // (the ground falls too much over a gate's breadth)
  std::vector<double> piers; std::vector<const Cell*> low; for (const Cell& c : w.cells) if ((c.y0 < .5 || c.y1 <= y1 + .01) && c.element != "buried" && c.element != "plinth") { low.push_back(&c); const auto& e = c.element; const auto is = [&](const char* q) { return e.find(q) != std::string::npos; }; if (is("/shop") || is("/glazed") || is("/garage") || is("/arcade") || is("/recessed")) taken.push_back({c.x0, c.x1}); else if (c.x0 > .5) piers.push_back(c.x0); }
  { Low q{ax, az, ux, uz, nx, nz, len, pave, seed, {}}; for (const Cell* c : low) if (c->element.find("/shop") != std::string::npos || c->element.find("/glazed") != std::string::npos) q.shops.push_back({c->x0, c->x1}); if (!q.shops.empty()) S.lows.push_back(std::move(q)); }
  // San Francisco's garage doors, one kind and colour a house (garage_doors.hpp), over the painted one
  if (!porte) { const double h1 = bay_houses::hash01(seed, 0x6a71), h2 = bay_houses::hash01(seed, 0x6a72); const bool old = plan.style == "victorian" || plan.style == "edwardian"; static const int OLD[16] = {2, 2, 2, 2, 3, 3, 3, 3, 1, 1, 0, 5, 5, 7, 7, 4}, NEW[16] = {0, 0, 0, 1, 1, 1, 5, 5, 5, 7, 7, 7, 4, 4, 6, 3};   // carriage leaves on the old houses, sectional and tilting ones in the avenues
    const int k = (old ? OLD : NEW)[(int)(h1 * 15.999)]; const double g = h2 * .9999, tone = .90 + .18 * bay_houses::hash01(seed, 0x6a73); fine::Tint paint = GARAGES[(size_t)(g < .42 ? g / .42 * 4 : 4 + (g - .42) / .58 * (double)(GARAGES.size() - 4))]; for (auto& q : paint) q *= tone;
    for (const Cell* c : low) if (c->element.find("/garage") != std::string::npos && !c->tint) { const double w1 = c->x1 - c->x0, at = std::max(baseY + .02, foot((c->x0 + c->x1) / 2) - DS_KERB), h = std::min({2.45, (c->y1 - c->y0) * .80, baseY + c->y1 - .3 - at}); if (w1 > 1.7 && h > 1.7) put(fine::GARAGE_DOOR + k, (c->x0 + c->x1) / 2, at, .02, k == 6 ? fine::Tint{.55, .56, .57} : paint, {.70, .68, .62}, h / 2.33, std::min(3.0, w1 * .92) / 2.72); } }
  // the door: t its middle, hw half its breadth, y its sill
  double t = -1, hw = 0, y = 0, top = 0; bool gate = false; const fine::Tint trim{.62, .60, .55};
  if (w.porte) { t = (w.porte->x0 + w.porte->x1) / 2; hw = (w.porte->x1 - w.porte->x0) / 2; top = w.porte->y1; gate = true; y = foot(t); const double up = std::max(0., y - DS_KERB - baseY); const fine::Tint c = one(HAUSSMANN_DOORS); if (up < .3) put(fine::PORTE, t, baseY + .02, .02, c, trim, top / 2.9, hw / 1.2); else if (top - up > 1.95) put(fine::PORTE, t, baseY + up + .02, .02, c, trim, (top - up) / 2.9, hw / 1.2); else t = -1; }   // (a street that climbs: at the pavement, lower)
  else if (w.door) { t = *w.door; hw = .75; top = std::min(2.65, y1 - 1.0) + .06; y = foot(t);
    if (!porte && ground && PLINTH_UNDER && ax == ax) { const double g = ground(ax + ux * t + nx * .5, az + uz * t + nz * .5) + DS_KERB; if (g < baseY - .05) y = std::max(g, baseY - 1.2); }   // (over a plinth: the door goes down to the pavement)
    if (!porte && (plan.ground == "garage" || plan.ground == "stoop" || plan.ground == "recessed")) {   // a San Francisco house's own (bay_houses.hpp), not a shop's: two steps up to it where the pavement and the storey have the room, else at the pavement
      const double roof = baseY + y1 - .14, up = pave >= DS_STEP_PAVE && roof - (y + .32) > 2.25 ? .32 : 0, sill = up > 0 ? y + up : y > baseY + .35 ? y : std::min(y, baseY + .06), h = std::min(2.45, (roof - sill) / 1.035);
      if (h > 1.85 && free_(t, .70)) { const int leaf = r() < .45 ? fine::FRONT_DOOR_GLASS : fine::FRONT_DOOR; if (up > 0) put(fine::DOOR_STEPS, t, y, .02, {1, 1, 1}, {.44, .43, .40}); put(leaf, t, sill, .02, one(BAY_DOORS), trim, h / 2.45, hw / .62); top = sill - baseY + h; y = sill; } else t = -1; }
    else if (top > 1.95 && free_(t, hw)) { if (porte) put(fine::PORTE, t, baseY + .06, .02, one(HAUSSMANN_DOORS), trim, (top - .06) / 2.9, hw / 1.2); else put(r() < .45 ? fine::FRONT_DOOR_GLASS : fine::FRONT_DOOR, t, baseY + .06, .02, one(BAY_DOORS), trim, (top - .06) / 2.45, hw / .62); } else t = -1; }
  buried(); if (t < 0) for (const Cell* c : low) { const std::string& e = c->element; const double m = (c->x0 + c->x1) / 2, cw = c->x1 - c->x0; const bool carriage = e.size() > 9 && e.compare(e.size() - 9, 9, "/carriage") == 0, stoop = !porte && e.size() > 6 && e.compare(e.size() - 6, 6, "/stoop") == 0; if (!(carriage && porte) && !stoop) continue; if (!free_(m, .7) || std::fabs(foot(m - .7) - foot(m + .7)) > DS_STEEP) continue;
      if (carriage) { t = m; hw = std::min(1.3, cw / 2 - .3); top = std::min(y1 - .7, 3.1); gate = hw > .9; y = foot(t); if (hw < .5) { t = -1; continue; } put(fine::PORTE, t, baseY + .02, .03, one(HAUSSMANN_DOORS), trim, top / 2.9, hw / 1.2); break; }
      if (pave < DS_STOOP_PAVE || y1 < DS_STOOP + 2.3) continue;
      t = m; hw = .62; y = foot(t); const double land = y + DS_STOOP; if (land - baseY + 2.3 > y1) { t = -1; continue; } const bool wood = r() < .5; const fine::Tint c2 = wood ? fine::Tint{.55, .53, .49} : fine::Tint{.40, .39, .36}; put(wood ? fine::STOOP_WOOD : fine::STOOP_IRON, t, y, .02, wood ? fine::Tint{.70, .68, .62} : fine::Tint{.05, .05, .055}, c2); const double h = std::min(2.45, y1 - (land - baseY) - .12); put(r() < .5 ? fine::FRONT_DOOR_GLASS : fine::FRONT_DOOR, t, land, .03, one(BAY_DOORS), trim, h / 2.45); top = land - baseY + h; y = land; taken.push_back({t - 1.0, t + 1.0}); break; }
  if (!porte) {   // a low iron fence or pickets before the house, open at door, steps and garage, turned back to the wall there; where the pavement is narrow low iron tight to the wall (fence_parts.hpp). front_fences.hpp then takes out what stands in a way
    int why = 0; double room = pave - FRONT_FREE;
    if (t < 0) why = 1; else if (len < 3) why = 2; else if (fence::h01(seed + 5) >= fence::FENCE_DENSITY * (plan.style == "stucco" ? FRONT_STUCCO : FRONT_SHARE)) why = 4; else if (S.off) for (int j = 0; j <= 4; j++) room = std::min(room, S.off(ax + ux * len * j / 4, az + uz * len * j / 4) - fence::FENCE_WAY_CLEAR - .02);
    if (!why && room < FRONT_TIGHT - .01) why = 3; if (!why) {
      std::vector<Gap> g = taken; g.push_back({t - std::max(hw, .62) - .35, t + std::max(hw, .62) + .35}); for (const Cell* c : low) if (c->element.find("/garage") != std::string::npos) g.push_back({c->x0 - .25, c->x1 + .25}); std::sort(g.begin(), g.end(), [](const Gap& a, const Gap& b) { return a.a < b.a; });
      const bool garden = room >= FRONT_GARDEN; const double D = garden ? std::min(FRONT_DEEP, room) : FRONT_TIGHT, tall = garden ? 1 : FRONT_TIGHT_TALL; const int part = !garden || fence::h01(seed + 6) < .6 ? 5 : 8; fine::Tint c; fence::paint(part, seed, c.data()); const double turn = M_PI / 2; why = 5;
      const auto run = [&](double a, double b) { if (b - a < FRONT_RUN) return; why = garden ? 7 : 6; const int k = std::max({1, (int)std::lround((b - a) / 2), (int)std::ceil(std::fabs(foot(b) - foot(a)) / .16)}); const double s = (b - a) / k;
        for (int j = 0; j <= k; j++) { put(fine::FENCE + part + 1, a + j * s, foot(a + j * s), D, c, c, tall); if (j < k) put(fine::FENCE + part, a + (j + .5) * s, foot(a + (j + .5) * s), D, c, c, tall, s / 2); }
        if (garden) for (double e : {a, b}) S.marks.push_back({fine::FENCE + part, ax + ux * e + nx * D / 2, foot(e), az + uz * e + nz * D / 2, yaw + turn, c, c, tall, D / 2}); };
      double at = .12; for (const Gap& q : g) { run(at, std::min(q.a, len - .12)); at = std::max(at, q.b); } run(at, len - .12);
      if (why == 7 && part == 5 && D > .95) S.marks.push_back({fine::FENCE + 7, ax + ux * (t - hw - .28) + nx * (D - .46), foot(t), az + uz * (t - hw - .28) + nz * (D - .46), yaw + turn + .12, c, c, 1, 1});   // its gate, open
    }
    if (t >= 0 && len >= 3) S.fronts.push_back({ax, az, ux, uz, nx, nz, len, seed});
    if (FRONT_LOG) { auto& n = (*FRONT_LOG)[plan.style + "/" + plan.ground]; n[0]++; n[(size_t)why]++; n[pave < 1.8 ? 8 : pave < 2.2 ? 9 : pave < 2.6 ? 10 : pave < 3.3 ? 11 : 12]++; }
  }
  if (t >= 0) {
    taken.push_back({t - hw - .1, t + hw + .1}); const double s = r() < .5 ? 1 : -1, e = t + s * (hw + .34), q = t - s * (hw + .34); const double no = porte ? 1 + std::floor(r() * r() * 160) : 100 + std::floor(r() * 1800);   // (an invented number: the map has none)
    const auto wallAt = [&](double x) { if (x < .15 || x > len - .15) return false; for (const auto& p : w.spans) if (x > p.t0 && x < p.t1) return false; return true; };
    if (porte) { const double at = wallAt(e) ? e : q; if (wallAt(at)) put(fine::NUMBER_ENAMEL, at, y + 2.15, .03, {no / 1000, 0, 0}); if (wallAt(e)) put(fine::DOOR_PHONE, e, y + 1.22, .03); if (gate) for (double k : {-1.0, 1.0}) if (r() < .75) put(r() < .5 ? fine::GUARD_IRON : fine::GUARD_STONE, t + k * (hw + .04), foot(t + k * hw), .05); if (r() < DS_SCRAPER && wallAt(q)) put(fine::SCRAPER, q, foot(q), .02); }
    else { const double at = wallAt(e) ? e : q, other = at == e ? q : e; if (wallAt(at)) { put(fine::NUMBER_BRASS, at, y + 1.85, .03, {no / 1000, 0, 0}); put(fine::DOOR_PHONE, at, y + 1.15, .03); } else put(fine::NUMBER_BRASS, t, top + baseY + .12, .05, {no / 1000, 0, 0}); if (r() < DS_BOX_STOOP) { if (wallAt(other)) put(fine::LETTER_BOX, other, y + 1.0, .03, one(BOXES)); else if (wallAt(at)) put(fine::LETTER_BOX, at, y + .78, .03, one(BOXES)); } }
    if (const double l = r(); l < (porte ? DS_LAMP * .5 : (double)DS_LAMP_STOOP)) for (double k : {-1.0, 1.0}) if ((porte || l < DS_LAMP_STOOP * DS_LAMP_PAIR || k == (wallAt(e) ? s : -s)) && wallAt(t + k * (hw + .30))) put(fine::DOOR_LAMP, t + k * (hw + .30), y + (porte ? 2.45 : 2.10), .04);
    if (const double up = y - foot(t), aside = up < .3 ? .42 : .80; r() < (porte ? DS_POTS : DS_POTS * 2) && up < (porte ? .3 : 1.7) && !gate) {   // (San Francisco: beside the steps)
      const int k = r() < .5 ? fine::DOOR_POT : fine::DOOR_BUSH; const fine::Tint p = r() < .5 ? fine::Tint{.48, .24, .14} : fine::Tint{.16, .17, .18}; for (double q2 : {-1.0, 1.0}) if (wallAt(t + q2 * (hw + aside))) put(k, t + q2 * (hw + aside), foot(t + q2 * (hw + aside)), .27, p, p, .9 + .3 * r()); }
    taken.push_back({t - hw - .7, t + hw + .7});
  }
  // the rain pipe, near one end of the front, as high as the wall
  if (r() < DS_PIPE) { const double at = r() < .5 ? .22 : len - .22, f = foot(at), h = baseY + plan.height - .35 - f; if (h > 3.5 && h < 40 && free_(at, .1)) { put(fine::DOWNPIPE, at, f, .01, porte ? fine::Tint{.44, .43, .40} : r() < .5 ? fine::Tint{.62, .60, .56} : fine::Tint{.30, .30, .30}, {1, 1, 1}, h / 10); taken.push_back({at - .12, at + .12}); } }
  if (porte) { const bool cellars = r() < DS_CELLAR; int n = 0; if (cellars) for (const Cell* c : low) { const double m = (c->x0 + c->x1) / 2, f = foot(m); if (n < 6 && c->x1 - c->x0 > 1.2 && f - baseY < .35 && free_(m, .45)) { put(fine::CELLAR, m, std::max(f + .06, baseY + .06), .015, {.52, .50, .46}); taken.push_back({m - .45, m + .45}); n++; } }
    if (r() < DS_HATCH && !piers.empty()) { const double at = piers[(size_t)std::floor(r() * (double)piers.size())]; if (free_(at, .22)) put(fine::METER_HATCH, at, foot(at) + .45, .015, r() < .5 ? fine::Tint{.52, .50, .46} : fine::Tint{.36, .37, .36}); } }
  else { if (r() < DS_METER) { const double at = r() < .5 ? .75 : len - .75; if (free_(at, .3)) { const int n = 1 + (int)(r() * 3); for (int k = 0; k < n; k++) { const double x = at < len / 2 ? at + k * .42 : at - k * .42; if (free_(x, .2)) put(fine::METER_BOX, x, foot(x) + .9, .015); } taken.push_back({at - 1.2, at + 1.2}); } }
    if (r() < DS_CELLAR) for (const Cell* c : low) { const double m = (c->x0 + c->x1) / 2; if (c->x1 - c->x0 > 1.3 && foot(m) - baseY < .3 && free_(m, .5)) { put(fine::CELLAR_GLASS, m, foot(m) + .08, .015, {.50, .48, .44}); taken.push_back({m - .5, m + .5}); } } }
  // San Francisco: a long stretch of bare wall on a street gets what belongs there: a steel service door, a roller shutter (neither on the wall with the house's own door, nor behind its fence), meters, a cellar's vent
  if (!porte && pave > 0 && len > DS_BARE) {
    taken.erase(std::remove_if(taken.begin(), taken.end(), [&](const Gap& g) { for (const Cell& c : w.cells) if (c.element == "buried" && c.x0 == g.a && c.x1 == g.b) return true; return false; }), taken.end());   // (a storey sunk into a climbing street is bare too: what follows stands at the pavement)
    std::vector<Gap> open = taken; for (const Cell* c : low) if (c->element.find("/window") != std::string::npos || c->element.find("/stoop") != std::string::npos || c->element.find("/carriage") != std::string::npos) open.push_back({c->x0, c->x1});
    std::sort(open.begin(), open.end(), [](const Gap& a, const Gap& b) { return a.a < b.a; }); std::vector<Gap> bare; double e = .2; for (const Gap& g : open) { if (g.a - e > DS_BARE) bare.push_back({e, g.a}); e = std::max(e, g.b); } if (len - .2 - e > DS_BARE) bare.push_back({e, len - .2});
    int i = (int)(bay_houses::hash01(seed, 0x6b01) * 4); for (const Gap& g : bare) { const int n = std::max(1, (int)std::floor((g.b - g.a) / 4.2)); for (int k = 0; k < n; k++, i++) { const double m = g.a + (g.b - g.a) * (k + .5) / n, f = foot(m) - DS_KERB, room = baseY + y1 - .25 - f, h = bay_houses::hash01(seed + k, 0x6b02);
      const fine::Tint steel = h < .4 ? fine::Tint{.30, .32, .33} : h < .7 ? fine::Tint{.20, .26, .24} : fine::Tint{.46, .45, .42};
      if (i % 4 == 0 && t < 0 && room > 2.0 && free_(m, .6)) { put(fine::FRONT_DOOR, m, f + .03, .02, steel, steel, std::min(2.2, room / 1.035) / 2.45, .8); if (h < .6) put(fine::DOOR_LAMP, m, f + 2.35, .04); taken.push_back({m - .6, m + .6}); }
      else if (i % 4 == 2 && t < 0 && room > 2.2 && !buriedAt(m, 1.4) && free_(m, 1.45)) { put(fine::GARAGE_DOOR + 6, m, f + .02, .02, steel, steel, std::min(2.45, room) / 2.33, 1); taken.push_back({m - 1.45, m + 1.45}); }
      else if ((i % 4 == 1 || i % 4 == 0) && room > 1.7 && free_(m, .75)) { for (int j = -1; j <= 1; j++) put(fine::METER_BOX, m + j * .45, foot(m + j * .45) + .9, .015); taken.push_back({m - .75, m + .75}); }
      else if (room > .8 && free_(m, .5)) { put(fine::CELLAR_GLASS, m, foot(m) + (room > 2 ? .5 : .08), .015, {.40, .40, .39}); taken.push_back({m - .5, m + .5}); } } } }
}
}  // namespace door_side
}  // namespace geo
