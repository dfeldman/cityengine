// facade_fine.hpp — PORT-ONLY: the moulded parts of an ordinary house front, near the rider: window surrounds with hood and keystone, sills, consoles and slab moulds under balconies, string courses, the bracketed
// cornice, dormers' frames, piers of grooved stone between the shops; brick (voussoirs, bands, dentils, cast-iron columns), San Francisco's boards (crowns, brackets, bays), postwar frames and slab edges.
// While a tile's houses are built (COLLECT set) wall() of buildings.hpp leaves PIECES here, 48 bytes each: what, on which wall, where. ride_port.cpp makes meshes of the pieces of a cell (build()) when the rider
// comes near and drops them behind him, so a tile costs no time and little memory. All corners go through the wall's own frame: any ring, however bent. Everything is made of two shapes: mould() = a profile run
// along the wall, mitred with its neighbours; sweep() = a profile run round an opening. GP_FINE=0 off, 1 shorter, 2 full.
#pragma once
#include <cstdlib>
#include "facade.hpp"
#include "facade_openings.hpp"
#include "mesh_builder.hpp"
#include "tune.hpp"

namespace geo {
inline V3 rgb(const std::string& hex);   // (buildings.hpp)
namespace facade_fine {
TUNE(double, FF_NEAR, 45);  TUNE(double, FF_FAR, 130); TUNE(double, FF_KEEP, 8);   // m from the eye to a cell: full parts, plain parts, how much farther before they go again
TUNE(double, FF_CELL, 32);        // m: a cell of pieces, one mesh a style
TUNE(double, FF_TONE, 1.0);      // the parts' tone over the wall's own
TUNE(double, FF_FRAME, 0.17);     // m: a stone surround's width ...
TUNE(double, FF_OUT, 0.075);      // ... and how far it stands out
TUNE(double, FF_HOOD, 0.26);      // m: a hood's depth
TUNE(double, FF_MODILLION, 0.46); // m: from bracket to bracket under a cornice
TUNE(double, FF_CORNICE, 0.55);   // m: the least depth of a Paris cornice
TUNE(double, FF_COURSE, 0.46);    // m: a grooved course of the ground storey
TUNE(double, FF_HOODED, 0.7);  TUNE(double, FF_KEYED, 0.75); TUNE(double, FF_PEDIMENT, 0.35); TUNE(double, FF_QUOINS, 0.45); TUNE(double, FF_CONSOLES, 0.9);   // shares of the houses
inline int quality() { static const int q = [] { const char* e = std::getenv("GP_FINE"); return e ? std::atoi(e) : 2; }(); return q; }

using C3 = std::array<float, 3>;
struct Wall { float ax, az, ux, uz, nx, nz, len, base, foot, seed, k0, k1; };   // k0, k1: how much a part standing 1 m out runs on past the wall's start and end
enum Kind : uint8_t { WINDOW, CORNICE, STRING, SLAB, CONSOLE, RUSTIC, QUOINS, BAND, DENTILS, COLUMN, VOUSSOIR, SEGMENT, CROWN, FRAME, DORMER, RAILTOP, PLINTH, BOARD, ESCAPE, PANEL };
enum : uint8_t { HOOD = 1, KEY = 2, SILL = 4, TRI = 8, ROUND = 16, EARS = 32, BRACKETS = 64, APRON = 128 };
struct Piece { uint32_t wall; Kind kind; uint8_t flags = 0; float x0, x1, y0, y1, d; C3 c; };
struct Cell { std::string style; double x0 = 1e9, z0 = 1e9, x1 = -1e9, z1 = -1e9; std::vector<Piece> p; };
struct Set { std::vector<Wall> walls; std::map<std::tuple<std::string, int, int>, size_t> at; std::vector<Cell> cells; size_t pieces = 0; };
inline thread_local Set* COLLECT = nullptr;
struct Collect { explicit Collect(Set* s) { COLLECT = quality() > 0 ? s : nullptr; } ~Collect() { COLLECT = nullptr; } };
struct Now { double foot = 0, seed = 0, k0 = 0, k1 = 0; };
inline thread_local Now NOW;
inline void building(double foot, double seed) { NOW = {foot, seed, 0, 0}; }
/** the corners at both ends of wall i of the ring: tan of half the turn, below 0 in an inner corner */
inline void join(const Ring& r, size_t i) {
  if (!COLLECT) return;
  const size_t n = r.size(); const auto dir = [&](size_t j) { const P2 &a = r[j % n], &b = r[(j + 1) % n]; const double x = b.x - a.x, z = b.z - a.z, l = std::max(1e-6, std::hypot(x, z)); return P2{x / l, z / l}; };
  const auto half = [](const P2& p, const P2& q) { const double c = p.x * q.x + p.z * q.z, out = q.x * p.z - q.z * p.x, t = std::sqrt(std::max(0.0, 1 - c) / std::max(0.05, 1 + c)); return std::min(1.6, t) * (out < 0 ? 1 : -1); };
  const P2 a = dir(i + n - 1), b = dir(i), c = dir(i + 1); NOW.k0 = half(a, b); NOW.k1 = half(b, c);
}

enum Family { STONE, RENDER, BRICK, WOOD, MODERN, NONE };
inline Family familyOf(const std::string& art) {
  static const std::map<std::string, Family> m = {{"haussmann", STONE}, {"classical", STONE}, {"opera", STONE}, {"chicago", BRICK}, {"marais", RENDER}, {"stucco", RENDER}, {"presidioStucco", RENDER}, {"brick", BRICK}, {"tenement", BRICK}, {"chinatown", BRICK}, {"vosges", BRICK},
    {"presidioBrick", BRICK}, {"brownstone", BRICK}, {"wharf", WOOD}, {"victorian", WOOD}, {"edwardian", WOOD}, {"sfapartment", WOOD}, {"capecod", WOOD}, {"presidio", WOOD}, {"bauhaus", MODERN}, {"parismodern", MODERN}, {"brutalist", MODERN}, {"towerblock", MODERN}};
  auto it = m.find(art); return it == m.end() ? NONE : it->second;
}
inline const Opening* openingOf(const std::string& el) { for (const Opening& o : OPENINGS) if (el == o.element) return &o; return nullptr; }
inline C3 tone(const V3& c, double k) { return {(float)std::min(.97, c[0] * k), (float)std::min(.97, c[1] * k), (float)std::min(.97, c[2] * k)}; }

/** does this wall get fine parts (then wall() leaves out what they replace)? */
inline bool on(const FacadePlan& plan, bool front, double len) { return COLLECT && front && len >= 0.6 && familyOf(artOf(plan.style)) != NONE && !(plan.dress && plan.dress->blank && *plan.dress->blank); }
/** a coarse feature that a fine part takes the place of: strips beside windows, hoods, keystones, consoles, modillions. What runs the whole wall stays, thinner, inside its mould (thin()) */
inline bool owns(const Feature& f) {
  if (!f.x0 || f.flat.value_or(false)) return false;
  if (f.kind == "bracket") return f.depth <= 0.75;
  if (f.kind == "pilaster") return f.depth <= 0.07 && *f.x1 - *f.x0 < 0.2;
  return f.kind == "cornice" && f.depth >= 0.05 && f.depth <= 0.31 && *f.x1 - *f.x0 < 4;
}
inline double thin(const Feature& f) { return f.x0 ? 1 : f.kind == "cornice" || f.kind == "stringCourse" ? 0.35 : 1; }

// ---- what a wall gets ------------------------------------------------------------------------------------------------------
struct Put {
  Set& S; uint32_t w; const std::string own; std::string style;
  void operator()(Kind k, uint8_t flags, double x0, double x1, double y0, double y1, double d, const C3& c) const {
    const Wall& q = S.walls[w]; const double t = (x0 + x1) / 2, x = q.ax + q.ux * t, z = q.az + q.uz * t; const auto key = std::make_tuple(style, (int)std::floor(x / FF_CELL), (int)std::floor(z / FF_CELL));
    auto it = S.at.find(key); if (it == S.at.end()) { it = S.at.emplace(key, S.cells.size()).first; S.cells.emplace_back(); S.cells.back().style = style; }
    Cell& s = S.cells[it->second]; s.x0 = std::min(s.x0, x); s.x1 = std::max(s.x1, x); s.z0 = std::min(s.z0, z); s.z1 = std::max(s.z1, z);
    s.p.push_back({w, k, flags, (float)x0, (float)x1, (float)y0, (float)y1, (float)d, c}); S.pieces++;
  }
};
struct Win { double x0, x1, y0, y1; int storey; double left, right; };
inline uint32_t addWall(double ax, double az, double ux, double uz, double nx, double nz, double len, double base, double k0, double k1) {
  COLLECT->walls.push_back({(float)ax, (float)az, (float)ux, (float)uz, (float)nx, (float)nz, (float)len, (float)base, (float)NOW.foot, (float)NOW.seed, (float)k0, (float)k1}); return (uint32_t)COLLECT->walls.size() - 1;
}

template <class Arches>
inline void wall(const WallPlan& w, const FacadePlan& plan, double ax, double az, double ux, double uz, double nx, double nz, double len, double baseY, const Arches& arches, bool curtain) {
  Set& S = *COLLECT; const std::string own = plan.style, art = artOf(plan.style); const Family fam = familyOf(art); const bool newWorld = plan.newWorld || (plan.dress && !plan.dress->haussmann && fam == WOOD);
  Put put{S, addWall(ax, az, ux, uz, nx, nz, len, baseY, NOW.k0, NOW.k1), own, own};
  if (fam == BRICK) put.style = "classical"; if (fam == WOOD) put.style = "stucco";   // (cut stone on brick, paint on wood)
  Rng r = rng(jsXor(std::floor(NOW.seed * 1e6), 0x7a11)); const double rHood = r(), rKey = r(), rPed = r(), rQuoin = r(), rCon = r(), rArch = r(), rBand = r(), rCorn = r();
  const V3 wallC = rgb(plan.palette.wall), trimC = rgb(plan.palette.trim); const C3 stone = fam == BRICK ? tone(wallC[0] - wallC[2] > .12 || wallC[0] < .45 ? V3{.80, .76, .67} : wallC, 1.03) : fam == WOOD ? tone(trimC, 1) : tone(wallC, FF_TONE), own2 = tone(wallC, fam == BRICK ? .92 : FF_TONE);
  const double H = plan.height; const int n = (int)plan.storeys.size(); if (!n) return;
  const auto hitsArch = [&](double x0, double x1, double y) { for (const auto& h : arches) if (x1 > h.t - h.half && x0 < h.t + h.half && y < h.top) return true; return false; };
  // the windows: the painted openings themselves
  std::vector<Win> W; std::vector<std::pair<double, double>> shut;   // shut: what stands in the ground storey
  const auto bayOver = [&](double x, double y) { for (const Feature& f : w.features) if ((f.kind == "bay" || f.kind == "turret") && f.x0 && x > *f.x0 && x < *f.x1 && y > f.y0 && y < f.y1) return true; return false; };
  for (const geo::Cell& c : w.cells) {
    if (c.element == "buried") continue;
    const size_t cut = c.element.rfind('/'); const std::string kind = cut == std::string::npos ? c.element : c.element.substr(cut + 1); const Opening* o = openingOf(c.element); const double cw = c.x1 - c.x0, ch = c.y1 - c.y0;
    int st = 0; for (int i = 0; i < n; i++) if (plan.storeys[(size_t)i].y0 <= c.y0 + 0.6) st = i;
    const double x0 = o ? c.x0 + cw * o->x0 : c.x0, x1 = o ? c.x0 + cw * o->x1 : c.x1; if (c.y0 < 1 && kind != "wall" && plan.storeys[0].y0 < .5) shut.push_back({x0 - .04, x1 + .04});
    if (!o || kind != "window" || curtain || hitsArch(c.x0, c.x1, c.y0) || bayOver((x0 + x1) / 2, (c.y0 + c.y1) / 2)) continue;
    W.push_back({x0, x1, c.y1 - ch * o->y1, c.y1 - ch * o->y0, st, x0 - c.x0, c.x1 - x1});
  }
  for (const auto& s : w.spans) shut.push_back({s.t0 - .02, s.t1 + .02});
  if (w.porte) shut.push_back({w.porte->x0 - .1, w.porte->x1 + .1}); if (w.door) shut.push_back({*w.door - .95, *w.door + .95});
  for (const auto& h : arches) shut.push_back({h.t - h.half - .1, h.t + h.half + .1});
  std::sort(shut.begin(), shut.end());
  // balconies, and what is on every storey
  struct Bal { double x0, x1, y, d; }; std::vector<Bal> bals; std::vector<char> hasBal((size_t)n, 0); double eaveY = -1, eaveD = 0;
  for (const Feature& f : w.features) {
    const double x0 = f.x0 ? *f.x0 : 0, x1 = f.x1 ? *f.x1 : len; if (hitsArch(x0, x1, f.y0)) continue;
    if (f.kind == "balcony") {
      if (f.depth < .3) { put(RAILTOP, 0, x0, x1, f.y0 + .95, 0, f.depth, tone(rgb(f.colour), 1)); continue; }
      bals.push_back({x0, x1, f.y0, f.depth}); for (int i = 0; i < n; i++) if (std::fabs(plan.storeys[(size_t)i].y0 - f.y0) < .4) hasBal[(size_t)i] = 1;
      const double top = f.y0 + (f.depth >= 1 ? .25 : .14); put(SLAB, fam == MODERN ? 0 : 1, x0, x1, f.y0, top, f.depth, fam == BRICK ? stone : own2); if (!f.glass.value_or(false)) put(RAILTOP, 1, x0, x1, f.y0 + .95, top, f.depth, tone(rgb(f.colour), 1));
    } else if (f.kind == "stringCourse" || (f.kind == "cornice" && !f.x0 && f.y1 < H - 1.2)) put(STRING, 0, 0, len, f.y0, f.y1, std::max(f.depth, fam == MODERN ? .05 : .09), stone);
    else if ((f.kind == "cornice" || f.kind == "parapet") && !f.x0 && (eaveY < 0 || f.y0 < eaveY)) { eaveY = f.y0; eaveD = std::max(eaveD, f.depth); }
    else if (f.kind == "bay" && f.x0) {   // a bay window: its three faces are walls of their own
      const double d = f.depth, B = f.x1 ? *f.x1 : x0; const bool sq = f.shape && *f.shape == "square", rd = f.shape && *f.shape == "rounded"; std::vector<std::array<double, 2>> q;
      if (rd) for (int i = 0; i <= 6; i++) { const double a = M_PI * i / 6; q.push_back({(x0 + B) / 2 - std::cos(a) * (B - x0) / 2, std::sin(a) * d}); } else if (sq) q = {{x0, 0}, {x0, d}, {B, d}, {B, 0}}; else q = {{x0, 0}, {x0 + d, d}, {B - d, d}, {B, 0}};
      const Opening* o = openingOf(art + "/window"); std::vector<P2> pt; for (auto& e : q) pt.push_back({ax + ux * e[0] + nx * e[1], az + uz * e[0] + nz * e[1]});
      for (size_t i = 0; i + 1 < pt.size(); i++) {
        const double ex = pt[i + 1].x - pt[i].x, ez = pt[i + 1].z - pt[i].z, l = std::hypot(ex, ez); if (l < .2) continue; const double k = rd ? .27 : sq ? 1 : .41;
        Put p{S, addWall(pt[i].x, pt[i].z, ex / l, ez / l, ez / l, -ex / l, l, baseY, i ? k : -k * .4, i + 2 < pt.size() ? k : -k * .4), own, put.style}; const double h = f.y1 - f.y0; const C3 c = fam == WOOD || fam == BRICK ? stone : own2;
        p(STRING, 0, 0, l, f.y0 - .02, f.y0 + .16, .12, c); p(CROWN, 0, 0, l, f.y1 - .3, f.y1 + .04, .2, c); if (!rd) { p(BOARD, 0, 0, .11, f.y0 + .16, f.y1 - .3, .04, c); p(BOARD, 0, l - .11, l, f.y0 + .16, f.y1 - .3, .04, c); }
        if (o && l > .7) p(WINDOW, SILL | (l > 1 ? HOOD : 0), l * o->x0, l * o->x1, f.y1 - h * o->y1, f.y1 - h * o->y0, .09, c);
        if (o && fam == WOOD && l > .7) p(PANEL, 0, l * o->x0, l * o->x1, f.y0 + .2, f.y1 - h * o->y1 - .14, .03, c);
      }
    } else if (f.kind == "fireEscape" && f.x0) put(ESCAPE, 0, x0, x1, f.y0, f.y1, f.depth, C3{.12f, .12f, .13f});
    else if (f.kind == "bracket" && fam == WOOD && f.depth > .15) put(CONSOLE, 0, x0, x1, f.y0, f.y1, f.depth, stone);
  }
  const auto balAt = [&](double x, double y) -> const Bal* { for (const Bal& b : bals) if (x > b.x0 - .1 && x < b.x1 + .1 && std::fabs(y - b.y) < .5) return &b; return nullptr; };
  // round every window
  const int noble = [&] { for (int i = 1; i < n; i++) if (hasBal[(size_t)i]) return i; return 1; }(); const bool arched = rArch < (newWorld ? .6 : .5);
  for (const Win& q : W) {
    const double sy1 = plan.storeys[(size_t)q.storey].y1, over = sy1 - q.y1, side = std::min(q.left, q.right), m = (q.x0 + q.x1) / 2; const bool low = q.storey == 0 && plan.storeys[0].kind == "ground"; const Bal* under = balAt(m, plan.storeys[(size_t)q.storey].y0);
    if (side < .03) continue;
    if (fam == STONE) {
      uint8_t f = 0; const bool top = q.storey == n - 1; if (!low && !top && rHood < FF_HOODED && over > .42) f |= HOOD | (q.storey == noble && side > .3 ? EARS : 0); if (rKey < FF_KEYED || low) f |= KEY; if (!under) f |= SILL;
      if ((f & HOOD) && q.storey == noble && rPed < FF_PEDIMENT && over > .75) f |= rPed < FF_PEDIMENT * .5 || (int)(m / std::max(1.0, q.x1 - q.x0 + q.left + q.right)) % 2 ? TRI : ROUND;
      if (low && over > .24) { f &= ~KEY; put(VOUSSOIR, KEY, q.x0, q.x1, q.y1 + .02, std::min(.5, over - .05) / 1.12, .095, stone); }   // in the grooved ground storey: a flat arch of leaning stones
      put(WINDOW, f, q.x0, q.x1, q.y0, q.y1, std::min((double)FF_FRAME, side * .8), stone);
      // little wall over the window: the hood is squeezed under the storey's line, unless a balcony hangs there
      if (!low && !top && !(f & HOOD) && rHood < FF_HOODED && over > .17 && !balAt(m, sy1)) { const double e = std::min((double)FF_FRAME, side * .8); put(CROWN, 0, q.x0 - e - .08, q.x1 + e + .08, q.y1 + std::min(.1, over * .4), q.y1 + std::min(.34, over - .01), FF_HOOD * .8, stone); }
    } else if (fam == RENDER) {
      if (newWorld) put(WINDOW, SILL | (rHood < .5 && over > .4 ? HOOD : 0), q.x0, q.x1, q.y0, q.y1, std::min(.12, side * .8), stone);
      else { if (!under) put(PANEL, SILL, q.x0 - .06, q.x1 + .06, q.y0 - .12, q.y0, .11, stone); if (rHood < .55 && over > .3 && q.storey > 0) put(CROWN, 0, q.x0 - .1, q.x1 + .1, q.y1 + .02, q.y1 + .24, .15, stone); else put(BAND, 0, q.x0 - .06, q.x1 + .06, q.y1, q.y1 + .16, .035, stone); }
    } else if (fam == BRICK) {
      if (!under) put(PANEL, SILL | (rKey < .6 ? BRACKETS : 0), q.x0 - .12, q.x1 + .12, q.y0 - .15, q.y0, .1, stone);
      const double rise = std::min(.24, over - .3); if (arched && rise > .1) put(SEGMENT, KEY, q.x0 - .05, q.x1 + .05, q.y1, rise, .1, stone); else put(VOUSSOIR, KEY, q.x0, q.x1, q.y1, std::min(.34, over - .06), .045, stone);
    } else if (fam == WOOD) put(WINDOW, SILL | APRON | (over > .3 ? HOOD : 0) | (rHood < .6 && over > .45 && side > .28 ? EARS : 0) | (rPed < .3 && over > .7 && q.storey == 1 ? TRI : 0), q.x0, q.x1, q.y0, q.y1, std::min(.13, side * .8), stone);
    else put(FRAME, SILL, q.x0, q.x1, q.y0, q.y1, .05, own2);
  }
  // consoles in pairs under the balconies, one each side of a window
  if (fam != MODERN && rCon < FF_CONSOLES) for (const Bal& b : bals) {
    std::vector<double> at; for (const Win& q : W) { const double m = (q.x0 + q.x1) / 2; if (std::fabs(plan.storeys[(size_t)q.storey].y0 - b.y) < .5 && m > b.x0 && m < b.x1) for (double s : {-1.0, 1.0}) at.push_back(m + s * ((q.x1 - q.x0) / 2 + std::min(.12, q.left * .4))); }
    if (b.x1 - b.x0 < 2.4 || at.empty()) at = {b.x0 + .2, b.x1 - .2};
    for (double x : at) if (x > .1 && x < len - .1) put(CONSOLE, 1, x - .1, x + .1, b.y - std::min(.72, .3 + b.d * .7), b.y, b.d * .88, own2);
  }
  // the ground storey: a plinth, and grooved stone between the shops; iron columns where they stand close
  const Storey& g = plan.storeys[0]; const bool ground = g.kind == "ground" && g.y0 < .5 && !curtain;
  if (ground && fam != MODERN && !(fam == WOOD && w.spans.empty())) {
    double at = 0; const auto gap = [&](double a, double b) {
      if (b - a < .16) return; const double top = g.y1 - (w.spans.empty() ? .3 : .34);
      if (newWorld && fam == BRICK && b - a < .75) { put(COLUMN, 0, (a + b) / 2 - .13, (a + b) / 2 + .13, 0, top, .16, stone); return; }
      put(PLINTH, 0, a, b, -.6, .5, .09, own2); if (fam == STONE || (fam == BRICK && !newWorld) || (fam == RENDER && !newWorld && b - a < 1.2 && rQuoin < .5)) put(RUSTIC, 0, a, b, .5, top, .055, stone); else if (b - a < 1.4 && b - a > .3) { put(BOARD, 0, a + .04, b - .04, .5, top - .3, .05, stone); put(CROWN, 0, a, b, top - .3, top, .12, stone); }
    };
    for (const auto& s : shut) { gap(at, std::min(len, s.first)); at = std::max(at, s.second); } gap(at, len);
    bool has = false; for (const Feature& f : w.features) has = has || f.kind == "stringCourse"; if (!has && n > 1 && fam != WOOD) put(STRING, 0, 0, len, g.y1 - .16, g.y1 + .08, .16, stone);
  }
  // bricks: bands of stone at the windows' heads and sills
  if (fam == BRICK && rBand < .65 && len > 2) for (int i = 1; i < n; i++) {
    double yh = -1, ys = -1; std::vector<std::pair<double, double>> no; for (const Win& q : W) if (q.storey == i) { yh = q.y1; ys = q.y0; no.push_back({q.x0 - .13, q.x1 + .13}); } if (no.empty()) continue; for (const Feature& f : w.features) if (f.x0 && (f.kind == "bay" || f.kind == "turret" || f.kind == "pilaster") && f.y1 > ys && f.y0 < yh) no.push_back({*f.x0, *f.x1}); std::sort(no.begin(), no.end());
    for (double y : {ys - .13, yh - .02, (ys + yh) / 2}) { if (y > yh - .1 ? false : y > ys && rBand > .3) continue; double at = 0; for (auto& e : no) { if (e.first - at > .1) put(BAND, 0, at, e.first, y, y + .11, .02, stone); at = std::max(at, e.second); } if (len - at > .1) put(BAND, 0, at, len, y, y + .11, .02, stone); }
  }
  // cornerstones only where the house turns a true corner: at a party wall they read as two heaps of loose stones
  if (rQuoin < FF_QUOINS && n > 2 && len > 4 && (fam == STONE || (fam == BRICK && !newWorld) || fam == RENDER)) for (int e = 0; e < 2; e++) if ((e ? NOW.k1 : NOW.k0) > .3) put(QUOINS, (uint8_t)e, e ? len - .5 : 0, e ? len : .5, g.y1 + .15, (eaveY > 0 ? eaveY : H) - .25, .05, stone);
  // the top
  if (eaveY > 0 && fam != MODERN) {
    const double d = std::max(eaveD, fam == STONE ? (double)FF_CORNICE : fam == WOOD ? .4 : .34);
    if (fam == BRICK) { Put brick = put; brick.style = own; brick(DENTILS, 0, 0, len, eaveY - .62, eaveY, d * .5, own2); }
    put(CORNICE, fam == STONE || fam == WOOD || rCorn < .4 ? 1 : 0, 0, len, eaveY, H + .08, d, stone);
  } else if (eaveY > 0) put(STRING, 0, 0, len, H - .12, H + .12, .14, own2);
}

/** a dormer of the roof (roofs.hpp addRoofscape): c = the middle of its face's foot; the wall under it is the ring's nearest side */
inline void dormer(const Ring& ring, const FacadePlan& plan, double cx, double cz, double cy, double w, double h) {
  if (!COLLECT || ring.size() < 3) return; double best = 1e9; P2 u{1, 0};
  for (size_t i = 0; i < ring.size(); i++) { const P2 &a = ring[i], &b = ring[(i + 1) % ring.size()]; const double ex = b.x - a.x, ez = b.z - a.z, l = std::hypot(ex, ez); if (l < 1) continue; const double t = ((cx - a.x) * ex + (cz - a.z) * ez) / (l * l), d = std::fabs((cx - a.x) * ez - (cz - a.z) * ex) / l; if (t > 0 && t < 1 && d < best) { best = d; u = {ex / l, ez / l}; } }
  const Family fam = familyOf(artOf(plan.style)); if (best > 6 || fam == NONE) return;
  Put put{*COLLECT, addWall(cx - u.x * 2, cz - u.z * 2, u.x, u.z, u.z, -u.x, 4, cy, 0, 0), plan.style, fam == BRICK ? "classical" : plan.style}; put(DORMER, (uint8_t)((int)(NOW.seed * 97) % 2 ? TRI : ROUND), 2 - w / 2, 2 + w / 2, 0, h, .1, tone(rgb(plan.palette.wall), FF_TONE));
}

// ---- pieces to triangles ----------------------------------------------------------------------------------------------------
using Pr = std::vector<std::array<double, 2>>;   // a profile: (y, out) from bottom to top, or (away from the opening, out) for sweep()
struct Draw {
  MeshBuilder& m; const Wall& w; V3 c;
  V3 at(double t, double y, double o) const { return {w.ax + w.ux * t + w.nx * o, w.base + y, w.az + w.uz * t + w.nz * o}; }
  V3 dir(double t, double y, double o) const { const double l = std::max(1e-9, std::sqrt(t * t + y * y + o * o)); return {(w.ux * t + w.nx * o) / l, y / l, (w.uz * t + w.nz * o) / l}; }
  void face(const std::array<std::array<double, 3>, 4>& p, const V3& n) const { std::array<V3, 4> q; std::array<V2, 4> uv; for (size_t i = 0; i < 4; i++) { q[i] = at(p[i][0], p[i][1], p[i][2]); uv[i] = {(p[i][0] + p[i][2]) / 2.4, (p[i][1] + p[i][2]) / 2.4}; } m.quad(q, n, uv, c, 0); }
  void mould(double t0, double t1, double k0, double k1, const Pr& p, bool caps = true) const {
    if (t1 - t0 < .01) return;
    for (size_t i = 0; i + 1 < p.size(); i++) {
      const double y0 = p[i][0], o0 = p[i][1], y1 = p[i + 1][0], o1 = p[i + 1][1]; if (std::fabs(y1 - y0) + std::fabs(o1 - o0) < 1e-4) continue;
      face({{{t0 - o0 * k0, y0, o0}, {t1 + o0 * k1, y0, o0}, {t1 + o1 * k1, y1, o1}, {t0 - o1 * k0, y1, o1}}}, dir(0, -(o1 - o0), y1 - y0));
      if (caps && std::fabs(y1 - y0) > 1e-4) { const double b = std::min(p.front()[1], p.back()[1]); face({{{t0 - b * k0, y0, b}, {t0 - o0 * k0, y0, o0}, {t0 - o1 * k0, y1, o1}, {t0 - b * k0, y1, b}}}, dir(-1, 0, 0)); face({{{t1 + b * k1, y0, b}, {t1 + o0 * k1, y0, o0}, {t1 + o1 * k1, y1, o1}, {t1 + b * k1, y1, b}}}, dir(1, 0, 0)); }
    }
  }
  void box(double t0, double t1, double y0, double y1, double o1, double o0 = 0) const { mould(t0, t1, 0, 0, {{y0, o0}, {y0, o1}, {y1, o1}, {y1, o0}}); }
  /** the profile round an open path: `away` is on the left of the way it runs */
  void sweep(const std::vector<std::array<double, 2>>& q, const Pr& p) const {
    std::vector<std::array<double, 2>> v(q.size()); const auto side = [&](size_t i) -> std::array<double, 2> { const double x = q[i + 1][0] - q[i][0], y = q[i + 1][1] - q[i][1], l = std::max(1e-6, std::hypot(x, y)); return {-y / l, x / l}; };
    for (size_t i = 0; i < q.size(); i++) { const auto a = side(i ? i - 1 : 0), b = side(i + 1 < q.size() ? i : i - 1); const double x = a[0] + b[0], y = a[1] + b[1], d = std::max(.3, (x * a[0] + y * a[1])); v[i] = {x / d, y / d}; }
    for (size_t i = 0; i + 1 < q.size(); i++) { const auto s = side(i); for (size_t j = 0; j + 1 < p.size(); j++) {
      const double r0 = p[j][0], o0 = p[j][1], r1 = p[j + 1][0], o1 = p[j + 1][1]; const auto P = [&](size_t k, double r, double o) -> std::array<double, 3> { return {q[k][0] + v[k][0] * r, q[k][1] + v[k][1] * r, o}; };
      face({{P(i, r0, o0), P(i + 1, r0, o0), P(i + 1, r1, o1), P(i, r1, o1)}}, dir(-(o1 - o0) * s[0], -(o1 - o0) * s[1], r1 - r0)); } }
  }
  void console(double t0, double t1, double y0, double y1, double d, bool full) const {
    const double h = y1 - y0; if (!full) { mould(t0, t1, 0, 0, {{y0, 0}, {y0 + h * .1, d * .3}, {y0 + h * .6, d * .6}, {y0 + h * .66, d}, {y1, d}, {y1, 0}}); return; }
    mould(t0, t1, 0, 0, {{y0, 0}, {y0 + .01, d * .16}, {y0 + h * .10, d * .27}, {y0 + h * .24, d * .28}, {y0 + h * .29, d * .22}, {y0 + h * .31, d * .46}, {y0 + h * .40, d * .57}, {y0 + h * .58, d * .60}, {y0 + h * .64, d * .54}, {y0 + h * .66, d * .84}, {y0 + h * .74, d * .97}, {y0 + h * .90, d}, {y1, d * .96}, {y1, 0}});
    const double e = (t1 - t0) * .17; mould(t0 - e, t1 + e, 0, 0, {{y1 - .07, d * .3}, {y1 - .06, d + .02}, {y1, d + .035}, {y1, d * .3}});
  }
};
inline Pr hoodPr(double y, double d, bool full) { return full ? Pr{{y, .02}, {y + .035, d * .32}, {y + .06, d * .36}, {y + .085, d * .8}, {y + .13, d * .9}, {y + .155, d}, {y + .19, d}, {y + .21, 0}} : Pr{{y, .02}, {y + .08, d * .8}, {y + .18, d}, {y + .2, 0}}; }

inline void build(MeshBuilder& out, const Set& S, const Cell& cell, int lod) {
  const bool full = lod == 0;
  for (const Piece& p : cell.p) {
    const Wall& w = S.walls[p.wall]; const size_t v0 = out.vertexCount(); Draw D{out, w, {p.c[0], p.c[1], p.c[2]}}; const double x0 = p.x0, x1 = p.x1, y0 = p.y0, y1 = p.y1, d = p.d, m = (x0 + x1) / 2; const auto is = [&](int f) { return (p.flags & f) != 0; };
    switch (p.kind) {
      case WINDOW: {
        const double e = d, o = FF_OUT * std::min(1.0, d / .15); D.sweep({{x0, y0}, {x0, y1}, {x1, y1}, {x1, y0}}, full ? Pr{{0, -.02}, {0, o * .6}, {e * .52, o * .6}, {e * .6, o}, {e * .94, o}, {e, 0}} : Pr{{0, -.02}, {0, o}, {e, o}, {e, 0}});
        if (is(SILL)) { D.mould(x0 - e - .04, x1 + e + .04, 0, 0, full ? Pr{{y0 - .13, 0}, {y0 - .10, .05}, {y0 - .07, .07}, {y0 - .06, .13}, {y0 - .01, .13}, {y0 + .005, -.02}} : Pr{{y0 - .12, 0}, {y0 - .08, .12}, {y0, .12}, {y0 + .005, 0}}); if (is(APRON) && full) for (double s : {x0 - e * .6, x1 + e * .6}) D.box(s - .05, s + .05, y0 - .3, y0 - .11, .08); }
        const double yh = y1 + e + (is(EARS) ? .16 : .02); const double hd = FF_HOOD * (d < .12 ? .7 : 1);
        if (is(HOOD)) {
          D.mould(x0 - e - .11, x1 + e + .11, 0, 0, hoodPr(yh, hd, full));
          if (is(EARS)) { if (full) D.box(x0 - e * .4, x1 + e * .4, y1 + e, yh + .01, .03); for (double s : {x0 - e * .5 - .02, x1 + e * .5 + .02}) D.console(s - .065, s + .065, yh - (full ? .36 : .3), yh + .05, hd * .78, full); }
          if (is(TRI | ROUND)) { const double a = x0 - e - .11, b = x1 + e + .11, yb = yh + .2, rise = (b - a) * (is(TRI) ? .2 : .17); std::vector<std::array<double, 2>> q; const int nq = is(TRI) ? 2 : full ? 8 : 4; for (int i = 0; i <= nq; i++) { const double s = (double)i / nq; q.push_back({a + (b - a) * s, yb + (is(TRI) ? rise * (1 - std::fabs(s * 2 - 1)) : rise * std::sin(M_PI * s))}); }
            D.sweep(q, full ? Pr{{-.05, .05}, {-.04, hd * .7}, {.0, hd * .8}, {.03, hd}, {.08, hd}, {.1, 0}} : Pr{{-.04, .05}, {-.04, hd * .8}, {.08, hd}, {.1, 0}}); for (int i = 0; i < nq; i++) D.face({{{q[(size_t)i][0], yb - .02, .05}, {q[(size_t)i + 1][0], yb - .02, .05}, {q[(size_t)i + 1][0], q[(size_t)i + 1][1], .05}, {q[(size_t)i][0], q[(size_t)i][1], .05}}}, D.dir(0, 0, 1)); }
        }
        if (is(KEY)) { const double t = is(HOOD) ? yh + .03 : y1 + e + .06; D.mould(m - .085, m + .085, 0, 0, full ? Pr{{y1 - .03, -.02}, {y1 - .03, o + .02}, {y1 + (t - y1) * .3, o + .055}, {t - .05, o + .08}, {t, o + .08}, {t, 0}} : Pr{{y1 - .03, 0}, {y1 - .03, o + .02}, {t, o + .07}, {t, 0}}); }
        break; }
      case FRAME: D.sweep({{x0, y0}, {x0, y1}, {x1, y1}, {x1, y0}}, {{0, -.03}, {0, .05}, {d, .05}, {d, 0}}); D.mould(x0 - .07, x1 + .07, 0, 0, {{y0 - .06, 0}, {y0 - .06, .1}, {y0 - .02, .11}, {y0, -.03}}); break;
      case PANEL:
        if (is(SILL)) { D.mould(x0, x1, 0, 0, full ? Pr{{y0, 0}, {y0 + .02, d * .6}, {y0 + .05, d}, {y1 - .02, d}, {y1 + .005, -.03}} : Pr{{y0, 0}, {y0 + .03, d}, {y1, d}, {y1, 0}}); if (is(BRACKETS) && full) for (double s : {x0 + .12, x1 - .12}) D.console(s - .05, s + .05, y0 - .17, y0 + .01, d * .8, false); }
        else if (y1 - y0 > .15) D.sweep({{x0 + .06, y0}, {x0 + .06, y1 - .06}, {x1 - .06, y1 - .06}, {x1 - .06, y0 + .06}, {x0 + .06, y0 + .06}}, {{0, 0}, {0, d}, {.05, d}, {.05, 0}});
        break;
      case STRING: { const double e = d, h = y1 - y0; D.mould(0, w.len, w.k0, w.k1, full ? Pr{{y0 - .04, 0}, {y0 - .02, e * .4}, {y0 + h * .38, e * .5}, {y0 + h * .5, e * .85}, {y0 + h * .62, e}, {y1 - h * .1, e}, {y1 + .015, 0}} : Pr{{y0 - .03, 0}, {y0, e * .5}, {y0 + h * .5, e}, {y1, e}, {y1 + .015, 0}}); break; }
      case CROWN: { const double h = y1 - y0; D.mould(x0, x1, x0 < .01 ? w.k0 : 0, x1 > w.len - .01 ? w.k1 : 0, full ? Pr{{y0, 0}, {y0 + h * .08, d * .25}, {y0 + h * .45, d * .3}, {y0 + h * .6, d * .7}, {y0 + h * .75, d * .92}, {y0 + h * .82, d}, {y1, d}, {y1 + .01, 0}} : Pr{{y0, 0}, {y0 + h * .5, d * .4}, {y0 + h * .8, d}, {y1, d}, {y1, 0}}); break; }
      case CORNICE: {
        const double h = std::max(.4, y1 - y0), a = y0 - .1; const Pr q = full ? Pr{{a - .1, 0}, {a - .07, .07}, {a, .08}, {a + .03, .12}, {a + .05, d * .36}, {y0 + h * .42, d * .38}, {y0 + h * .46, d * .46}, {y0 + h * .56, d * .52}, {y0 + h * .58, d * .92}, {y0 + h * .74, d * .94}, {y0 + h * .78, d * 1.0}, {y0 + h * .9, d * 1.1}, {y0 + h * .96, d * 1.16}, {y1 + .02, d * 1.16}, {y1 + .04, d * .2}, {y1 + .04, -.1}}
          : Pr{{a - .08, 0}, {a, d * .36}, {y0 + h * .5, d * .45}, {y0 + h * .58, d * .92}, {y0 + h * .78, d}, {y1 + .02, d * 1.16}, {y1 + .04, -.1}};
        D.mould(0, w.len, w.k0, w.k1, q);
        if (p.flags & 1 && w.len > 1) { const int k = std::max(1, (int)std::lround(w.len / FF_MODILLION)); const double yb = y0 + h * .3, yt = y0 + h * .575; for (int i = 0; i < k; i++) { const double t = (i + .5) * w.len / k; if (full) D.mould(t - .075, t + .075, 0, 0, {{yb, d * .34}, {yb + .01, d * .55}, {yb + (yt - yb) * .4, d * .72}, {yb + (yt - yb) * .5, d * .88}, {yt, d * .88}, {yt, d * .34}}); else D.mould(t - .075, t + .075, 0, 0, {{yb, d * .34}, {yb, d * .86}, {yt, d * .86}}); } }
        break; }
      case DENTILS: {   // corbelled bricks: three courses, each farther out, the lowest on little blocks
        const double h = y1 - y0; D.mould(0, w.len, w.k0, w.k1, {{y0 + h * .34, 0}, {y0 + h * .34, d * .34}, {y0 + h * .5, d * .34}, {y0 + h * .5, d * .6}, {y0 + h * .78, d * .6}, {y0 + h * .78, d}, {y1 + .02, d}, {y1 + .02, 0}});
        const double step = full ? .24 : .48; const int k = std::max(1, (int)std::lround(w.len / step)); for (int i = 0; i < k; i++) { const double t = (i + .5) * w.len / k, b = step * .26; D.mould(t - b, t + b, 0, 0, {{y0, 0}, {y0 + .01, d * .3}, {y0 + h * .35, d * .3}}, full); if (full) D.mould(t - b, t + b, 0, 0, {{y0 + h * .56, d * .58}, {y0 + h * .56, d * .95}, {y0 + h * .79, d * .95}}); }
        break; }
      case SLAB: { const double h = y1 - y0; const bool k = p.flags & 1; const Pr q = k ? Pr{{y0 - .07, d - .16}, {y0 - .05, d - .04}, {y0 + h * .2, d - .01}, {y0 + h * .35, d + .04}, {y0 + h * .5, d + .07}, {y1 - .01, d + .07}, {y1 + .008, d - .03}} : Pr{{y0 - .01, d - .1}, {y0 - .01, d + .02}, {y1 - .04, d + .03}, {y1 + .008, d + .03}, {y1 + .008, d - .05}};
        D.mould(x0 - .05, x1 + .05, 0, 0, q, false); for (double s : {x0 - .05, x1 + .03}) D.box(s, s + .02, y0 - (k ? .05 : 0), y1 + .006, d + (k ? .05 : .02)); if (full && k) D.mould(x0, x1, 0, 0, {{y0 - .09, 0}, {y0 - .05, .08}, {y0, .12}}); break; }
      case RAILTOP: { const double o = d - .03; D.box(x0, x1, y0 - .015, y0 + .03, o + .045, o - .015); if (!full) break; if (p.flags & 1) for (double s : {x0 + .01, x1 - .01}) { D.box(s - .015, s + .015, y0 - .015, y0 + .03, o, 0); D.box(s - .01, s + .01, y1 + .06, y1 + .08, o, 0); const int k = std::max(2, (int)(d / .12)); for (int i = 0; i < k; i++) { const double q = (i + .5) * d / k; D.box(s - .008, s + .008, y1, y0, q + .008, q - .008); } D.box(s - .022, s + .022, y1, y0 + .09, o + .05, o + .005); } break; }
      case CONSOLE: D.console(x0, x1, y0, y1, d, full); break;
      case PLINTH: D.mould(x0, x1, x0 < .01 ? w.k0 : 0, x1 > w.len - .01 ? w.k1 : 0, {{y0, d}, {y1 - .07, d}, {y1 - .02, d * .55}, {y1, 0}}); break;
      case RUSTIC: {
        const int k = std::max(1, (int)std::lround((y1 - y0) / FF_COURSE)); const double c = (y1 - y0) / k, b = .022; const double ka = x0 < .01 ? w.k0 : 0, kb = x1 > w.len - .01 ? w.k1 : 0;
        const double wide = x1 - x0; const int nb = wide > 1.3 ? (int)std::lround(wide / .85) : 1;
        for (int i = 0; i < k; i++) { const double a = y0 + i * c + .012, e = y0 + (i + 1) * c - .012; const Pr q{{a, 0}, {a + b, d}, {e - b, d}, {e, 0}}; const double s = wide / nb, off = nb > 1 && i % 2 ? s / 2 : 0; double t = x0; for (int j = 0; j <= nb; j++) { const double u = std::min(x1, x0 + (j + 1) * s - off); if (u - t > .05) D.mould(t + (t > x0 + .01 ? .012 : 0), u - (u < x1 - .01 ? .012 : 0), t < x0 + .01 ? ka : -.3, u > x1 - .01 ? kb : -.3, q, full || wide < 1.3); t = u; } }
        break; }
      case QUOINS: { const double c = .4; const int k = (int)((y1 - y0) / c); const bool e = p.flags & 1; for (int i = 0; i < k; i++) { const double l = i % 2 ? .34 : .56, a = y0 + i * c + .012, b = y0 + (i + 1) * c - .012; const Pr q = full ? Pr{{a, 0}, {a + .02, d}, {b - .02, d}, {b, 0}} : Pr{{a, 0}, {a, d}, {b, d}, {b, 0}}; if (e) D.mould(w.len - l, w.len, -.3, w.k1, q); else D.mould(0, l, w.k0, -.3, q); } break; }
      case BAND: D.mould(x0, x1, x0 < .01 ? w.k0 : 0, x1 > w.len - .01 ? w.k1 : 0, {{y0, 0}, {y0, d}, {y1, d}, {y1, 0}}); break;
      case BOARD: D.box(x0, x1, y0, y1, d); break;
      case VOUSSOIR: {   // a flat arch: stones that lean outwards, the middle one higher and farther out
        const int k = full ? 7 : 1; const double wd = x1 - x0 + .16, h = y1; for (int i = 0; i < k; i++) { const double a = m - wd / 2 + wd * i / k, b = a + wd / k, sp = .34; const bool key = full && i == k / 2; const double t = h * (key ? 1.12 : i % 2 ? .82 : 1), o = key ? d + .05 : d + (i % 2 ? .008 : 0), g = full ? .006 : 0; const auto lean = [&](double x) { return x + (x - m) * sp * t / std::max(.4, wd); };
          D.face({{{a + g, y0 - .01, o}, {b - g, y0 - .01, o}, {lean(b) - g, y0 + t, o}, {lean(a) + g, y0 + t, o}}}, D.dir(0, 0, 1)); D.face({{{a, y0 - .01, 0}, {b, y0 - .01, 0}, {b, y0 - .01, o}, {a, y0 - .01, o}}}, D.dir(0, -1, 0)); D.face({{{lean(a), y0 + t, 0}, {lean(b), y0 + t, 0}, {lean(b), y0 + t, o}, {lean(a), y0 + t, o}}}, D.dir(0, 1, 0));
          D.face({{{a + g, y0 - .01, 0}, {a + g, y0 - .01, o}, {lean(a) + g, y0 + t, o}, {lean(a) + g, y0 + t, 0}}}, D.dir(-1, 0, 0)); D.face({{{b - g, y0 - .01, 0}, {b - g, y0 - .01, o}, {lean(b) - g, y0 + t, o}, {lean(b) - g, y0 + t, 0}}}, D.dir(1, 0, 0)); }
        break; }
      case SEGMENT: {   // a segmental hood: a filled arch over the straight head, a mould round it on two stops, a keystone
        const int k = full ? 8 : 4; std::vector<std::array<double, 2>> q; for (int i = 0; i <= k; i++) { const double s = (double)i / k * 2 - 1; q.push_back({m + (x1 - x0) / 2 * s, y0 + .02 + y1 * (1 - s * s)}); }
        for (int i = 0; i < k; i++) D.face({{{q[(size_t)i][0], y0 - .01, .03}, {q[(size_t)i + 1][0], y0 - .01, .03}, {q[(size_t)i + 1][0], q[(size_t)i + 1][1], .03}, {q[(size_t)i][0], q[(size_t)i][1], .03}}}, D.dir(0, 0, 1));
        D.sweep(q, full ? Pr{{0, .02}, {0, d * .6}, {.07, d * .6}, {.09, d}, {.14, d}, {.16, 0}} : Pr{{0, .02}, {0, d}, {.15, d}, {.15, 0}}); for (double s : {x0 - .05, x1 + .05}) D.console(s - .08, s + .08, y0 - .2, y0 + .06, d * 1.05, full);
        D.mould(m - .09, m + .09, 0, 0, {{y0 - .02, 0}, {y0 - .02, d * .9}, {y0 + y1 + .22, d * 1.4}, {y0 + y1 + .22, 0}}); break; }
      case COLUMN: {   // cast iron: half a round shaft on a foot, a leafy capital under a plate
        const double rr = (x1 - x0) / 2, h = y1; const int k = full ? 8 : 4; const auto ring_ = [&](double a, double b, double r0, double r1) { for (int i = 0; i < k; i++) { const double p0 = M_PI * i / k, p1 = M_PI * (i + 1) / k, pm = (p0 + p1) / 2; D.face({{{m - std::cos(p0) * r0, a, std::sin(p0) * r0}, {m - std::cos(p1) * r0, a, std::sin(p1) * r0}, {m - std::cos(p1) * r1, b, std::sin(p1) * r1}, {m - std::cos(p0) * r1, b, std::sin(p0) * r1}}}, D.dir(-std::cos(pm), (r0 - r1) / std::max(.05, b - a), std::sin(pm))); } };
        D.box(m - rr * 1.5, m + rr * 1.5, -.5, .5, rr * 1.5); ring_(.5, .6, rr * 1.35, rr); ring_(.6, h - .62, rr, rr * .84); ring_(h - .62, h - .56, rr * 1.05, rr * 1.05); ring_(h - .56, h - .34, rr * .88, rr * 1.45); D.box(m - rr * 1.7, m + rr * 1.7, h - .34, h - .24, rr * 1.7); D.box(m - rr * 1.4, m + rr * 1.4, h - .24, h, rr * 1.4); break; }
      case DORMER: {
        for (double s : {x0 - .04, x1 - .13}) { D.box(s, s + .17, 0, y1, d); if (full) { D.box(s - .02, s + .19, 0, .16, d + .03); D.box(s - .015, s + .185, y1 - .2, y1 - .1, d + .025); } } D.mould(x0 - .04, x1 + .04, 0, 0, {{0, 0}, {.02, d + .05}, {.12, d + .05}, {.14, 0}}); D.mould(x0 - .12, x1 + .12, 0, 0, hoodPr(y1 - .1, .28, full));
        const double a = x0 - .12, b = x1 + .12, rise = is(TRI) ? .44 : .46; const int k = is(TRI) ? 2 : full ? 8 : 4; std::vector<std::array<double, 2>> q; for (int i = 0; i <= k; i++) { const double s = (double)i / k; q.push_back({a + (b - a) * s, y1 + .1 + (is(TRI) ? rise * (1 - std::fabs(2 * s - 1)) : rise * std::sin(M_PI * s))}); }
        for (int i = 0; i < k; i++) D.face({{{q[(size_t)i][0], y1 + .05, .125}, {q[(size_t)i + 1][0], y1 + .05, .125}, {q[(size_t)i + 1][0], q[(size_t)i + 1][1], .125}, {q[(size_t)i][0], q[(size_t)i][1], .125}}}, D.dir(0, 0, 1)); D.sweep(q, {{-.05, .12}, {-.04, .22}, {.02, .28}, {.07, .28}, {.09, -.3}});
        if (full) D.mould(m - .07, m + .07, 0, 0, {{y1 + .02, .1}, {y1 + .04, .3}, {y1 + .2, .24}, {y1 + .3, .12}}); break; }
      case ESCAPE: {   // more iron on a fire escape: bars, the ladder's rungs and stringers, struts to the wall
        if (!full) break; for (double t = x0 + .1; t < x1; t += .125) D.box(t - .008, t + .008, y0 + .05, y0 + 1.0, d + .008, d - .008); for (double t : {x0 + .1, (x0 + x1) / 2, x1 - .1}) D.mould(t - .02, t + .02, 0, 0, {{y0 - .5, 0}, {y0 - .02, d * .95}, {y0 + .04, d * .95}, {y0 - .44, 0}});
        const double a = x0 + .2, b = x1 - .2, h = y1 - y0, oa = d * .55; const int k = std::max(4, (int)(h / .22)); for (int i = 1; i < k; i++) { const double s = (double)i / k, t = a + (b - a) * s, y = y0 + .05 + h * s; D.box(t - .1, t + .1, y, y + .025, oa + .3, oa - .3); } for (double q : {oa - .3, oa + .3}) D.face({{{a, y0 + .0, q}, {b, y0 + h + .0, q}, {b, y0 + h + .13, q}, {a, y0 + .13, q}}}, D.dir(0, 0, 1)); break; }
    }
    for (size_t v = v0; v < out.vertexCount(); v++) { out.uvs2.push_back(w.foot); out.uvs2.push_back(w.seed + 9); }
  }
}
}  // namespace facade_fine
}  // namespace geo
