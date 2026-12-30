// arcades.hpp — src/render/arcades.ts (buildArcades: piers, arches, spandrel, balcony slab with consoles and railing, a lantern at every crown, the gallery ceiling)
// and src/city/arcade-fronts.ts (findArcades: the raised `building:part` strips over a covered=arcade footway, and their street walls). Line-by-line port, TS names kept.
// The TS layer's Babylon tail (new Mesh, cartoonMaterial 'cartoonLandmark', renderingGroupId 3, lampGlowMesh) is the caller's: buildArcades returns the MeshBuilder
// and the lanterns' LampLights (lampGlowMesh(lights, heightAt) when glowWanted()). `terrain.heightAt` is the template parameter HeightAt (double(double x, double z)).
#pragma once
#include <algorithm>
#include <cmath>
#include <functional>
#include <limits>
#include <map>
#include <optional>
#include <set>
#include <string>
#include <unordered_map>
#include <vector>
#include "avatarkit/jsmath.hpp"
#include "city_data.hpp"
#include "facade.hpp"
#include "hand_looks.hpp"
#include "js_atrig.hpp"
#include "js_trig.hpp"
#include "lamp_glow.hpp"
#include "tune.hpp"
#include "boulevard_furniture.hpp"
#include "limestone_grade.hpp"

namespace geo {
namespace arcades {

using P = XZ;  // arcade-fronts.ts:13 type P = { x, z }

// ============================================================ arcade-fronts.ts
/** detection thresholds (m) (arcade-fronts.ts:18 ARCADE_FIND) */
struct ArcadeFindT {
  double minRaise = 5.5, maxRaise = 12;
  double minUnder = 4;
  double stripDepth = 7.5;
  double classicalRaise = 7;
  double probe = 1.2;
  double mergeDeg = 12, minEdge = 1.2;
};
inline constexpr ArcadeFindT ARCADE_FIND{};
/** ARCADE_FIND.styles /^(haussmann|marais|vosges|classical)$/ */
TUNE(double, ANY_STYLE, 0);   // 1 (port): a strip of any other style is an arcade too, where the map has a covered footway under it and a building behind it (0: as the TS)
inline bool stylesOk(const std::string& s) { return s == "haussmann" || s == "marais" || s == "vosges" || s == "classical"; }

struct ArcadeFront { P a, b, n; double raise = 0, depth = 0, footAt = 0; bool end = false; };  // arcade-fronts.ts:39
struct Arcade { double id = 0; std::string style; std::vector<ArcadeFront> fronts; std::vector<P> ring; double under = 0; bool plain = false; };  // :55   plain (port): straight posts, no arches

inline bool inside(const std::vector<P>& r, double x, double z) {  // :60
  bool o = false;
  for (size_t i = 0, j = r.size() - 1; i < r.size(); j = i++) {
    if ((r[i].z > z) != (r[j].z > z) && x < ((r[j].x - r[i].x) * (z - r[i].z)) / (r[j].z - r[i].z) + r[i].x) o = !o;
  }
  return o;
}

/** :69 a ring's straight walls: near-collinear edges merged, slivers folded in */
inline std::vector<std::pair<P, P>> straightWalls(const std::vector<P>& ring) {
  const ArcadeFindT& F = ARCADE_FIND;
  const size_t n = ring.size();
  size_t start = 0; double sharp = -1;
  auto turn = [&](size_t i) -> double {
    const P& a = ring[(i + n - 1) % n]; const P& b = ring[i]; const P& c = ring[(i + 1) % n];
    const double a1 = jsAtan2(b.z - a.z, b.x - a.x), a2 = jsAtan2(c.z - b.z, c.x - b.x);
    double d = std::fabs(a2 - a1);
    if (d > M_PI) d = 2 * M_PI - d;
    return d;
  };
  for (size_t i = 0; i < n; i++) { const double t = turn(i); if (t > sharp) { sharp = t; start = i; } }
  std::vector<std::pair<P, P>> walls;
  P a = ring[start];
  std::optional<double> dir;
  for (size_t k = 1; k <= n; k++) {
    const P& p = ring[(start + k) % n];
    const P& q = ring[(start + k - 1) % n];
    const double len = jsHypot({p.x - q.x, p.z - q.z});
    const double ang = jsAtan2(p.z - q.z, p.x - q.x);
    if (!dir) { dir = ang; continue; }
    double d = std::fabs(ang - *dir);
    if (d > M_PI) d = 2 * M_PI - d;
    if (d * 180 / M_PI > F.mergeDeg && len >= F.minEdge) {
      walls.push_back({a, q});
      a = q;
      dir = ang;
    }
  }
  walls.push_back({a, ring[start]});
  std::vector<std::pair<P, P>> out;
  for (const auto& w : walls) if (jsHypot({w.second.x - w.first.x, w.second.z - w.first.z}) >= F.minEdge) out.push_back(w);
  return out;
}

/** :105 the arcaded strips among a tile's buildings (`buildings` includes the neighbours), with their street fronts */
inline std::vector<Arcade> findArcades(const std::vector<const PackedBuilding*>& buildings, const std::vector<const PackedEdge*>& edges) {
  const ArcadeFindT& F = ARCADE_FIND;
  {  // (most tiles have no candidate at all: nothing more to look at)
    bool any = false;
    for (const PackedBuilding* b : buildings) { const double mh = b->minHeight ? *b->minHeight : 0; if (mh >= F.minRaise && mh <= F.maxRaise && (ANY_STYLE > 0 || stylesOk(b->style))) { any = true; break; } }
    if (!any) return {};
  }
  const double CELL = 40;
  struct Item { const PackedBuilding* b; std::vector<P> r; double x0, x1, z0, z1; };
  std::vector<Item> items; items.reserve(buildings.size());
  std::unordered_map<int64_t, std::vector<size_t>> grid;
  auto gkey = [](int gx, int gz) -> int64_t { return ((int64_t)gx << 32) ^ (int64_t)(uint32_t)gz; };
  for (const PackedBuilding* b : buildings) {
    Item it; it.b = b; it.r = unpackPoints(b->ring);
    double x0 = INFINITY, x1 = -INFINITY, z0 = INFINITY, z1 = -INFINITY;
    for (const P& q : it.r) { x0 = jsMin(x0, q.x); x1 = jsMax(x1, q.x); z0 = jsMin(z0, q.z); z1 = jsMax(z1, q.z); }
    it.x0 = x0; it.x1 = x1; it.z0 = z0; it.z1 = z1;
    items.push_back(std::move(it));
  }
  for (size_t i = 0; i < items.size(); i++) {
    const Item& it = items[i];
    for (int gx = (int)std::floor(it.x0 / CELL); gx <= (int)std::floor(it.x1 / CELL); gx++)
      for (int gz = (int)std::floor(it.z0 / CELL); gz <= (int)std::floor(it.z1 / CELL); gz++) grid[gkey(gx, gz)].push_back(i);
  }
  auto at = [&](double x, double z, auto&& test, const PackedBuilding* notB = nullptr) -> bool {
    auto g = grid.find(gkey((int)std::floor(x / CELL), (int)std::floor(z / CELL)));
    if (g == grid.end()) return false;
    for (size_t qi : g->second) {
      const Item& q = items[qi];
      if (q.b != notB && x >= q.x0 && x <= q.x1 && z >= q.z0 && z <= q.z1 && test(*q.b) && inside(q.r, x, z)) return true;
    }
    return false;
  };
  auto grounded = [](const PackedBuilding& b) { return (b.minHeight ? *b.minHeight : 0) < 1; };
  auto raisedPart = [&](const PackedBuilding& b) { return (b.minHeight ? *b.minHeight : 0) >= F.minRaise; };
  std::vector<std::vector<P>> feet;
  for (const PackedEdge* e : edges) if (e->passage && e->foot) feet.push_back(unpackPoints(e->points));
  std::vector<Arcade> out;
  for (const Item& it : items) {
    const PackedBuilding& b = *it.b; const std::vector<P>& r = it.r;
    const double raise = b.minHeight ? *b.minHeight : 0;
    if (raise < F.minRaise || raise > F.maxRaise || r.size() < 3) continue;
    const bool other = !stylesOk(b.style);   // (port)
    if ((other && ANY_STYLE <= 0) || (b.style == "classical" && raise < F.classicalRaise)) continue;
    // how much foot passage runs under it, sampled every half metre
    double under = 0;
    std::vector<const std::vector<P>*> mine;
    for (const std::vector<P>& f : feet) {
      double here = 0;
      for (size_t i = 1; i < f.size(); i++) {
        const double l = jsHypot({f[i].x - f[i - 1].x, f[i].z - f[i - 1].z});
        if (f[i].x < it.x0 - 3 && f[i - 1].x < it.x0 - 3) continue;
        if (f[i].x > it.x1 + 3 && f[i - 1].x > it.x1 + 3) continue;
        for (double t = 0.25; t < l; t += 0.5) {
          const double x = f[i - 1].x + (f[i].x - f[i - 1].x) * t / l, z = f[i - 1].z + (f[i].z - f[i - 1].z) * t / l;
          if (x >= it.x0 && x <= it.x1 && z >= it.z0 && z <= it.z1 && inside(r, x, z)) here += 0.5;
        }
      }
      if (here > 0) mine.push_back(&f);
      under += here;
    }
    const auto walls = straightWalls(r);
    std::vector<ArcadeFront> fronts;
    bool backed = false;
    for (const auto& w : walls) {
      const P& a = w.first; const P& c = w.second;
      const double len = jsHypot({c.x - a.x, c.z - a.z});
      const double ux = (c.x - a.x) / len, uz = (c.z - a.z) / len;
      // the outward normal: whichever side of the wall's middle is outside the strip
      double nx = uz, nz = -ux;
      const double mx = (a.x + c.x) / 2, mz = (a.z + c.z) / 2;
      if (inside(r, mx + nx * 0.3, mz + nz * 0.3)) { nx = -nx; nz = -nz; }
      // the ground just outside and just inside, at three points along the wall
      int open = 0, behind = 0, beneath = 0;
      for (double s : {0.2, 0.5, 0.8}) {
        const double px = a.x + (c.x - a.x) * s, pz = a.z + (c.z - a.z) * s;
        if (at(px + nx * F.probe, pz + nz * F.probe, grounded)) behind++;
        else if (at(px + nx * F.probe, pz + nz * F.probe, raisedPart, &b)) {}  // cont++
        else open++;
        if (!at(px - nx * F.probe, pz - nz * F.probe, grounded)) beneath++;
      }
      if (behind >= 2) backed = true;
      if (open < 2 || beneath < 2) continue;
      // the gallery's depth: walk in from the wall's middle until the ground building behind (or the strip's far side)
      double depth = 0;
      for (double d = 0.5; d < 20; d += 0.25) {
        const double x = mx - nx * d, z = mz - nz * d;
        if (at(x, z, grounded) || !inside(r, x, z)) break;
        depth = d;
      }
      // the nearest passage centreline under the strip, measured in from this wall at its middle
      double footAt = INFINITY;
      for (const std::vector<P>* fp : mine) {
        const std::vector<P>& f = *fp;
        for (size_t i = 1; i < f.size(); i++) {
          const double dx = f[i].x - f[i - 1].x, dz = f[i].z - f[i - 1].z;
          const double t = jsMax(0, jsMin(1, ((mx - f[i - 1].x) * dx + (mz - f[i - 1].z) * dz) / jsOr1(dx * dx + dz * dz)));
          const double qx = f[i - 1].x + dx * t, qz = f[i - 1].z + dz * t;
          const double along = (qx - a.x) * ux + (qz - a.z) * uz;
          if (along < -1 || along > len + 1) continue;
          const double off = -((qx - mx) * nx + (qz - mz) * nz);
          if (off > -0.5) footAt = jsMin(footAt, jsMax(0, off));
        }
      }
      if (depth < 1) continue;
      fronts.push_back({a, c, {nx, nz}, raise, depth, footAt, depth > F.stripDepth});
    }
    if (fronts.empty()) continue;
    // a mapped arcade passage under it — or, where none is mapped (the blocks the bake cut back), a shallow strip with its building behind it
    bool shallow = false;
    if (backed) for (const ArcadeFront& f : fronts) if (!f.end) { shallow = true; break; }
    if (under < F.minUnder && !shallow) continue;
    if (other && (under < F.minUnder || !backed)) continue;   // (port)
    out.push_back({b.id, b.style, std::move(fronts), r, under, other});
  }
  return out;
}

// ============================================================ arcades.ts
/** the arcade's dimensions (m) and colours — tune here (arcades.ts:42 ARC) */
struct ArcT {
  double bay = 4.1;
  double pierW = 1.1, pierD = 0.95;
  double plinthH = 0.55, plinthOut = 0.05;
  double capH = 0.32, capOut = 0.09;
  double rise = 1;
  double aboveCrown = 1.15;
  double minImpost = 3;
  int archSeg = 10;
  double slabH = 0.24, slabOut = 0.62;
  double consoleStep = 0.8, consoleW = 0.16, consoleH = 0.55, consoleOut = 0.5;
  double railH = 0.95, railStep = 0.2, barW = 0.025, railT = 0.05, railIn = 0.06;
  double rod = 0.55, lantern = 0.8;
  double rideClear = 0.45, roadClear = 0.2;
  double parallelClear = 0.12, parallelDeg = 15;
  double slide = 1.0;
  double shadeIn = 0.82, shadeUnder = 0.72;
  double ceilDrop = 0.12, shadeCeil = 1.15;
  V3 iron{0.07, 0.075, 0.075};
};
inline constexpr ArcT ARC{};

/** what a build drew, for checking (arcades.ts:93 ARCADE_STATS, per call here; the TS accumulates over the session) */
struct Stats { int arcades = 0, piers = 0, dropped = 0, slid = 0, lanterns = 0; double minClear = INFINITY; };

struct Seg { double ax, az, bx, bz, clear; };
struct Rect4 { double x0, z0, x1, z1; };
struct Result { MeshBuilder mesh; std::vector<LampLight> lights; Stats stats; bool drew = false; };

inline V3 shade(const V3& c, double k) { return {c[0] * k, c[1] * k, c[2] * k}; }

/** arcades.ts:104 the strip's wall colour, as the mesher picked it (city_buildings.hpp: the area's palettes, else the region's, then planFacade's draw) */
inline V3 wallColour(const PackedBuilding& b, const Profile& profile) {
  const std::vector<XZ> ring = unpackPoints(b.ring);
  const P r0 = ring[0];
  const std::string& style = b.style;
  std::vector<Palette> own;
  const std::vector<Palette>* pal = nullptr;
  if (!b.palette.isNull()) { own = {paletteFromJson(b.palette)}; pal = &own; }
  else if (const std::vector<Palette>* ap = areaPalettes(r0.x, r0.z, style)) pal = ap;
  else { auto it = profile.buildings.palettes.find(style); if (it != profile.buildings.palettes.end()) pal = &it->second; }
  Osm osm; osm.levels = b.levels; osm.height = b.height; osm.minHeight = b.minHeight;
  Palette wp = planFacade(style, b.id, osm, pal).palette;
  std::string wall = wp.wall;
  if (profile.buildings.graded) { Palette g; g.wall = wall; g.roof = "#000000"; wall = gradePalette(g).wall; }
  return rgb(wall);
}

/** :115 distance from point (x, z) to segment a–b */
inline double segDist(double x, double z, double ax, double az, double bx, double bz) {
  const double dx = bx - ax, dz = bz - az;
  const double t = jsMax(0, jsMin(1, ((x - ax) * dx + (z - az) * dz) / jsOr1(dx * dx + dz * dz)));
  return jsHypot({ax + dx * t - x, az + dz * t - z});
}

/** :132 one street wall of a strip: its piers, arches, spandrel, balcony and lanterns. True if anything was drawn here. */
template <class HeightAt, class Mine>
inline bool frontArcade(MeshBuilder& out, std::vector<LampLight>& lights, Stats& st, const ArcadeFront& f, double top, const V3& stone, const V3& inner, const V3& under,
                        HeightAt&& heightAt, const std::vector<Seg>& segs, Mine&& mine) {
  const double len = jsHypot({f.b.x - f.a.x, f.b.z - f.a.z});
  const double ux = (f.b.x - f.a.x) / len, uz = (f.b.z - f.a.z) / len;
  const double nx = f.n.x, nz = f.n.z;
  /** a point on the wall: t along it, d out from it (negative: into the gallery), y absolute */
  auto P_ = [&](double t, double d, double y) -> V3 { return {f.a.x + ux * t + nx * d, y, f.a.z + uz * t + nz * d}; };
  auto XZ_ = [&](double t, double d) -> XZ { return {f.a.x + ux * t + nx * d, f.a.z + uz * t + nz * d}; };
  auto N_ = [&](double su, double sn, double sy) -> V3 { return {ux * su + nx * sn, sy, uz * su + nz * sn}; };
  const std::array<V2, 4> UV{{{0, 0}, {1, 0}, {1, 1}, {0, 1}}};
  const double W = ARC.pierW, D = jsMin(ARC.pierD, jsMax(0.4, f.depth - 1.2));
  // the crown, the impost, the rise every full bay's arch has
  const double crown = top - ARC.aboveCrown;
  auto ground = [&](double t) -> double { return heightAt(XZ_(t, -D / 2).x, XZ_(t, -D / 2).z); };
  const double g0 = jsMin(jsMin(ground(0), ground(len / 2)), ground(len));
  const double n = jsMax(1, jsRound((len - W) / ARC.bay));
  const double step = (len - W) / n;
  const double hs0 = (step - W) / 2;
  const double rise0 = jsMax(0.3, jsMin(hs0 * ARC.rise, crown - (g0 + ARC.minImpost)));
  const double impost = crown - rise0;
  if (impost - g0 < 2.2 || hs0 < 0.6) return false;
  // the piers' centres, each slid along or left out where it would stand in a ride edge's way
  auto clearAt = [&](double tc) -> double {
    double worst = INFINITY;
    for (const Seg& s : segs) {
      const double sl = jsOr1(jsHypot({s.bx - s.ax, s.bz - s.az}));
      const bool along = std::fabs(((s.bx - s.ax) * ux + (s.bz - s.az) * uz) / sl) > jsCos(ARC.parallelDeg * M_PI / 180);
      const double need = along && s.clear == ARC.rideClear ? ARC.parallelClear : s.clear;
      // the pier's footprint, sampled at its corners and middle
      const double pts[5][2] = {{0, -D / 2}, {-W / 2, 0}, {W / 2, 0}, {-W / 2, -D}, {W / 2, -D}};
      for (const auto& q : pts) {
        const XZ p = XZ_(tc + q[0], q[1]);
        worst = jsMin(worst, segDist(p.x, p.z, s.ax, s.az, s.bx, s.bz) - need);
      }
    }
    return worst;
  };
  std::vector<double> piers;
  // (virtual piers, not drawn: a wall end standing in for a pier that had to be left out)
  std::set<double> notDrawn;
  for (int k = 0; k <= (int)n; k++) {
    double tc = W / 2 + k * step;
    if (clearAt(tc) < 0) {
      std::optional<double> found;
      for (double s = 0.25; s <= ARC.slide && !found; s += 0.25) {
        for (double sg : {-1.0, 1.0}) {
          const double t2 = tc + sg * s;
          if (t2 < W / 2 || t2 > len - W / 2) continue;
          if (clearAt(t2) >= 0) { found = t2; break; }
        }
      }
      const XZ own = XZ_(tc, -D / 2);
      if (!found) {
        if (mine(own.x, own.z)) st.dropped++;
        // (an end pier left out: the end arch springs from the wall's end, so the wall is not left open over a pier's width)
        if (k == 0 || k == (int)n) { const double tv = k == 0 ? -W / 2 : len + W / 2; notDrawn.insert(tv); piers.push_back(tv); }
        continue;
      }
      tc = *found;
      if (mine(own.x, own.z)) st.slid++;
    }
    const XZ at = XZ_(tc, -D / 2);
    if (mine(at.x, at.z)) st.minClear = jsMin(st.minClear, clearAt(tc));
    piers.push_back(tc);
  }
  bool drew = false;
  const double ownTop = top - ARC.slabH;
  // ── the piers
  auto obox = [&](double t0, double t1, double d0, double d1, double y0, double y1, const V3& c, const V3& cIn, bool bottom = false) {
    out.quad({{P_(t0, d1, y0), P_(t1, d1, y0), P_(t1, d1, y1), P_(t0, d1, y1)}}, N_(0, 1, 0), UV, c, FIXED);
    out.quad({{P_(t0, d0, y0), P_(t1, d0, y0), P_(t1, d0, y1), P_(t0, d0, y1)}}, N_(0, -1, 0), UV, cIn, FIXED);
    out.quad({{P_(t0, d0, y0), P_(t0, d1, y0), P_(t0, d1, y1), P_(t0, d0, y1)}}, N_(-1, 0, 0), UV, c, FIXED);
    out.quad({{P_(t1, d0, y0), P_(t1, d1, y0), P_(t1, d1, y1), P_(t1, d0, y1)}}, N_(1, 0, 0), UV, c, FIXED);
    out.quad({{P_(t0, d0, y1), P_(t1, d0, y1), P_(t1, d1, y1), P_(t0, d1, y1)}}, V3{0, 1, 0}, UV, c, FIXED);
    if (bottom) out.quad({{P_(t0, d0, y0), P_(t1, d0, y0), P_(t1, d1, y0), P_(t0, d1, y0)}}, V3{0, -1, 0}, UV, under, FIXED);
  };
  for (double tc : piers) {
    const XZ p = XZ_(tc, -D / 2);
    if (!mine(p.x, p.z) || notDrawn.count(tc)) continue;
    drew = true;
    st.piers++;
    const double g = heightAt(p.x, p.z) - 0.3;
    const double o = ARC.plinthOut, c = ARC.capOut;
    obox(tc - W / 2 - o, tc + W / 2 + o, -D - o, o, g, g + 0.3 + ARC.plinthH, stone, inner);
    obox(tc - W / 2, tc + W / 2, -D, 0, g + 0.3 + ARC.plinthH, impost - ARC.capH, stone, inner);
    obox(tc - W / 2 - c, tc + W / 2 + c, -D - c, c, impost - ARC.capH, impost, stone, inner, true);
    // the wall over the pier, both faces, up to the slab (outside) and the soffit (inside)
    out.quad({{P_(tc - W / 2, 0, impost), P_(tc + W / 2, 0, impost), P_(tc + W / 2, 0, ownTop), P_(tc - W / 2, 0, ownTop)}}, N_(0, 1, 0), UV, stone, FIXED);
    out.quad({{P_(tc - W / 2, -D, impost), P_(tc + W / 2, -D, impost), P_(tc + W / 2, -D, top), P_(tc - W / 2, -D, top)}}, N_(0, -1, 0), UV, inner, FIXED);
  }
  // ── the openings between piers: arch, spandrel, lantern
  for (size_t k = 1; k < piers.size(); k++) {
    const double tL = piers[k - 1] + W / 2, tR = piers[k] - W / 2;
    const double hs = (tR - tL) / 2, tm = (tL + tR) / 2;
    if (hs < 0.3) continue;
    const XZ mid = XZ_(tm, -D / 2);
    if (!mine(mid.x, mid.z)) continue;
    drew = true;
    const double rise = jsMin(hs * ARC.rise, rise0);
    const double R = (hs * hs + rise * rise) / (2 * rise);
    const double cy = impost + rise - R;
    const double th = avatarkit::jsAsin(jsMin(1, hs / R));
    std::vector<std::array<double, 4>> pts;  // t, y, sin, cos
    for (int i = 0; i <= ARC.archSeg; i++) {
      const double ph = -th + (2 * th * i) / ARC.archSeg;
      pts.push_back({tm + R * jsSin(ph), cy + R * jsCos(ph), jsSin(ph), jsCos(ph)});
    }
    pts[0][0] = tL; pts[0][1] = impost;
    pts[ARC.archSeg][0] = tR; pts[ARC.archSeg][1] = impost;
    for (int i = 0; i < ARC.archSeg; i++) {
      const double t0 = pts[i][0], y0 = pts[i][1], s0 = pts[i][2], c0 = pts[i][3];
      const double t1 = pts[i + 1][0], y1 = pts[i + 1][1], s1 = pts[i + 1][2], c1 = pts[i + 1][3];
      // the spandrel strips over the arch, outside up to the slab, inside up to the soffit
      out.quad({{P_(t0, 0, y0), P_(t1, 0, y1), P_(t1, 0, ownTop), P_(t0, 0, ownTop)}}, N_(0, 1, 0), UV, stone, FIXED);
      out.quad({{P_(t0, -D, y0), P_(t1, -D, y1), P_(t1, -D, top), P_(t0, -D, top)}}, N_(0, -1, 0), UV, inner, FIXED);
      // the arch's underside, facing its centre
      const double sm = (s0 + s1) / 2, cm = (c0 + c1) / 2;
      out.quad({{P_(t0, 0, y0), P_(t1, 0, y1), P_(t1, -D, y1), P_(t0, -D, y0)}}, N_(-sm, 0, -cm), UV, under, FIXED);
    }
    // the lantern on its rod from the crown, in the middle of the arch's thickness
    const XZ lc = XZ_(tm, -D / 2);
    const double yTop = impost + rise - ARC.rod;
    const double yBase = yTop - LN_H * ARC.lantern;
    tube(out, {{lc.x, impost + rise + 0.02, lc.z}, {lc.x, yTop - 0.02, lc.z}}, {0.018}, 3, ARC.iron);
    lanternBoulevard(out, lc.x, yBase, lc.z, ARC.lantern, false);
    LampLight L; L.x = lc.x; L.z = lc.z; L.h = yBase + 0.35 * ARC.lantern - heightAt(lc.x, lc.z); L.r = 3.2;
    lights.push_back(L);
    st.lanterns++;
  }
  // ── the balcony slab, its consoles and railing, along the whole wall, in pieces each tile owns by its middle
  const double pieces = jsMax(1, std::ceil(len / 4));
  for (int k = 0; k < (int)pieces; k++) {
    const double t0 = (len * k) / pieces, t1 = (len * (k + 1)) / pieces;
    const XZ mid = XZ_((t0 + t1) / 2, 0);
    if (!mine(mid.x, mid.z)) continue;
    drew = true;
    // (the wall's own face under the slab, between the piers' tops, is the spandrel; past the end piers it is closed here)
    obox(t0, t1, 0, ARC.slabOut, ownTop, top, stone, stone, true);
    for (double t = t0 + ARC.consoleStep / 2; t < t1; t += ARC.consoleStep) {
      // an S-console: a deep block under the slab over a shallower one (the scroll, read from the street)
      const double w = ARC.consoleW / 2;
      obox(t - w, t + w, 0, ARC.consoleOut, ownTop - ARC.consoleH * 0.45, ownTop, stone, stone, true);
      obox(t - w, t + w, 0, ARC.consoleOut * 0.45, ownTop - ARC.consoleH, ownTop - ARC.consoleH * 0.45, stone, stone, true);
    }
    // the railing: top and bottom rails, and bars between
    const double dR = ARC.slabOut - ARC.railIn, rt = ARC.railT / 2;
    obox(t0, t1, dR - rt, dR + rt, top + ARC.railH - ARC.railT, top + ARC.railH, ARC.iron, ARC.iron);
    obox(t0, t1, dR - rt, dR + rt, top + 0.06, top + 0.06 + ARC.railT, ARC.iron, ARC.iron);
    for (double t = t0 + ARC.railStep / 2; t < t1; t += ARC.railStep) {
      const double w = ARC.barW / 2;
      out.quad({{P_(t - w, dR, top), P_(t + w, dR, top), P_(t + w, dR, top + ARC.railH), P_(t - w, dR, top + ARC.railH)}}, N_(0, 1, 0), UV, ARC.iron, FIXED);
      out.quad({{P_(t - w, dR, top), P_(t + w, dR, top), P_(t + w, dR, top + ARC.railH), P_(t - w, dR, top + ARC.railH)}}, N_(0, -1, 0), UV, ARC.iron, FIXED);
    }
  }
  return drew;
}

TUNE(double, POST_BAY, 5.5); TUNE(double, POST_HALF, 0.28); TUNE(double, POST_IN, 0.1);   // m (port): from post to post at most, half a post's width, how far its face stands in from the wall above
/** (port) a front of no Paris style: square posts from the ground to the storey above, each where no way needs the room; `stood`: those of the other fronts */
template <class HeightAt, class Mine>
inline bool plainFront(MeshBuilder& out, Stats& st, std::vector<P>& stood, const ArcadeFront& f, double top, const V3& stone, const V3& inner, HeightAt&& heightAt, const std::vector<Seg>& segs, Mine&& mine) {
  const double len = jsHypot({f.b.x - f.a.x, f.b.z - f.a.z}), h = POST_HALF, in = POST_IN + POST_HALF; if (len < 2 * in + 0.2) return false;
  const double ux = (f.b.x - f.a.x) / len, uz = (f.b.z - f.a.z) / len, run = len - 2 * in; const int gaps = std::max(1, (int)std::ceil(run / POST_BAY)); bool drew = false;
  const auto free = [&](double x, double z) { for (const Seg& s : segs) if (segDist(x, z, s.ax, s.az, s.bx, s.bz) < s.clear + h) return false; return true; };
  for (int k = 0; k <= gaps; k++) {
    const double t = in + run * k / gaps; std::optional<P> at;
    for (double s = 0; s <= ARC.slide && !at; s += 0.25) for (double sg : {-1.0, 1.0}) {   // (moved along the wall, as the piers are)
      const double q = t + sg * s; if (at || q < in - 1e-6 || q > len - in + 1e-6) continue;
      const P c{f.a.x + ux * q - f.n.x * in, f.a.z + uz * q - f.n.z * in}; if (free(c.x, c.z)) at = c;
    }
    if (!at) { st.dropped++; continue; }
    bool twice = false; for (const P& q : stood) twice |= jsHypot({q.x - at->x, q.z - at->z}) < 2 * h + 0.3; if (twice) continue;   // (a corner's post belongs to both its walls)
    stood.push_back(*at); if (!mine(at->x, at->z)) continue;
    drew = true; st.piers++; const double g = heightAt(at->x, at->z) - 0.3;
    const auto V = [&](double a, double b, double y) { return V3{at->x + ux * a + f.n.x * b, y, at->z + uz * a + f.n.z * b}; }; const V3 along{ux, 0, uz}, outw{f.n.x, 0, f.n.z};
    const auto face = [&](double a0, double b0, double a1, double b1, const V3& n, const V3& c) { out.quad({{V(a0, b0, g), V(a1, b1, g), V(a1, b1, top), V(a0, b0, top)}}, n, std::array<V2, 4>{{{0, 0}, {1, 0}, {1, 1}, {0, 1}}}, c, FIXED); };
    face(-h, h, h, h, outw, stone); face(-h, -h, h, -h, {-outw[0], 0, -outw[2]}, inner); face(-h, -h, -h, h, {-along[0], 0, -along[2]}, stone); face(h, -h, h, h, along, stone);
  }
  return drew;
}

/** :56 buildArcades up to the Babylon tail: the tile's arcades from its 3x3 neighbourhood (`buildings`, `edges` = near.around), the tile's rect `rect` */
template <class HeightAt>
inline Result buildArcades(const std::vector<const PackedBuilding*>& buildings, const std::vector<const PackedEdge*>& edges, HeightAt&& heightAt, const Profile& profile, const Rect4& rect,
                           /** (port) strips some other builder draws */ const std::function<bool(const ArcadeFront&)>& skip = {}) {
  Result res;
  std::vector<Arcade> arcs = findArcades(buildings, edges);
  if (skip) arcs.erase(std::remove_if(arcs.begin(), arcs.end(), [&](const Arcade& a) { for (const ArcadeFront& f : a.fronts) if (skip(f)) return true; return false; }), arcs.end());
  if (arcs.empty()) return res;
  auto mine = [&](double x, double z) -> bool { return x >= rect.x0 && x < rect.x1 && z >= rect.z0 && z < rect.z1; };
  std::map<double, const PackedBuilding*> byId;
  for (const PackedBuilding* b : buildings) byId[b->id] = b;
  // the ride edges near the arcades, as segments (with the clearance each asks for)
  std::vector<Seg> segs;
  {
    double x0 = INFINITY, x1 = -INFINITY, z0 = INFINITY, z1 = -INFINITY;
    for (const Arcade& a : arcs) for (const XZ& q : a.ring) { x0 = jsMin(x0, q.x); x1 = jsMax(x1, q.x); z0 = jsMin(z0, q.z); z1 = jsMax(z1, q.z); }
    for (const PackedEdge* e : edges) {
      const std::vector<XZ> p = unpackPoints(e->points);
      const double clear = e->foot || e->passage ? ARC.rideClear : e->width / 2 + ARC.roadClear;
      for (size_t i = 1; i < p.size(); i++) {
        const XZ &a = p[i - 1], &b = p[i];
        if (jsMax(a.x, b.x) < x0 - 15 || jsMin(a.x, b.x) > x1 + 15 || jsMax(a.z, b.z) < z0 - 15 || jsMin(a.z, b.z) > z1 + 15) continue;
        segs.push_back({a.x, a.z, b.x, b.z, clear});
      }
    }
  }
  MeshBuilder& out = res.mesh;
  bool drew = false;
  for (const Arcade& arc : arcs) {
    const PackedBuilding& b = *byId[arc.id];
    const V3 stone = wallColour(b, profile);
    const V3 inner = shade(stone, ARC.shadeIn);
    const V3 under = shade(stone, ARC.shadeUnder);
    // the soffit the mesher drew: the strip's foot plus its raise (city.ts: b.baseY on a v3 city)
    double foot = 0;
    if (b.baseY) foot = *b.baseY;
    else { foot = INFINITY; for (const XZ& q : arc.ring) foot = jsMin(foot, heightAt(q.x, q.z)); }
    bool any = false;
    for (const ArcadeFront& f : arc.fronts) if (mine((f.a.x + f.b.x) / 2, (f.a.z + f.b.z) / 2)) { any = true; break; }
    if (any) res.stats.arcades++;
    // the gallery's ceiling, in the stone, just under the strip's soffit (drawn by the tile its first corner is in)
    if (mine(arc.ring[0].x, arc.ring[0].z)) {
      const size_t v0 = out.vertexCount(), i0 = out.indices.size();
      Ring ring; for (const XZ& q : arc.ring) ring.push_back({q.x, q.z});
      capPolygonWithHoles(out, {ring}, foot + arc.fronts[0].raise - ARC.ceilDrop, shade(stone, ARC.shadeCeil), FIXED);
      for (size_t v = v0; v < out.vertexCount(); v++) out.normals[v * 3 + 1] = -1;
      for (size_t k = i0; k < out.indices.size(); k += 3) std::swap(out.indices[k], out.indices[k + 1]);
      drew = true;
    }
    if (arc.plain) { std::vector<P> stood; for (const ArcadeFront& f : arc.fronts) drew = plainFront(out, res.stats, stood, f, foot + f.raise, stone, inner, heightAt, segs, mine) || drew; continue; }
    for (const ArcadeFront& f : arc.fronts) drew = frontArcade(out, res.lights, res.stats, f, foot + f.raise, stone, inner, under, heightAt, segs, mine) || drew;
  }
  res.drew = drew && !out.indices.empty();
  if (!res.drew) { res.mesh = MeshBuilder(); res.lights.clear(); }
  return res;
}

}  // namespace arcades
}  // namespace geo
