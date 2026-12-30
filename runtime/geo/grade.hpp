// Port of src/city/grade.ts: the streets' own level (BUGS.md #38). Code frame: x east, z north, metres.
#pragma once
#include "tune.hpp"
#include <algorithm>
#include <array>
#include <cmath>
#include <functional>
#include <memory>
#include <optional>
#include <string>
#include <unordered_map>
#include <vector>
#include "jsnum.hpp"
#include "package.hpp"

namespace geo {

// grade.ts:28 A carriageway covering a point sets its level over any nearer footway's
TUNE(bool, FOOT_YIELDS, true);
// grade.ts:31 how far past a corridor a park's grass is still held under the street (m)
TUNE(double, GRASS_MARGIN, 8);
// grade.ts:33 how far under the street's level the grass is held inside its corridor (m)
TUNE(double, GRASS_DROP, 0.12);
// grade.ts:35 how fast the cap rises away from the corridor (m per m)
TUNE(double, GRASS_SLOPE, 0.5);

// PORT-ONLY. Two carriageways side by side at different heights: the nearer one's level held up to the middle between them, a kerb of up to a metre across the road where the two run together (Geary Boulevard, Market Street, Sunset
// Boulevard), and the wheels cut through its corner. Where both cover a point their levels now run into one another; over BLEND_MOST a wall stands between them, as before
TUNE(double, BLEND_FROM, 0.15); TUNE(double, BLEND_FULL, 0.35); TUNE(double, BLEND_END, 1.3); TUNE(double, BLEND_MOST, 1.8);
// PORT-ONLY. A street lies open to the sky: where the bare ground stands over its level it is cut down to it (terrain.hpp heightNow). Not under another street, not a path below ground, not deeper than OPEN_DEEP (an untagged tunnel)
TUNE(bool, OPEN_CUTS, true); TUNE(double, OPEN_FROM, 0.3); TUNE(double, OPEN_FULL, 0.9); TUNE(double, OPEN_DEEP, 8.0); TUNE(double, OPEN_UNDER, 1.5);

// grade.ts:16 a 10 m cell's key, as a number (15 bits each)
inline int32_t gradeCellKey(double gx, double gz) { return ((toInt32(gx) & 0x7fff) << 15) | (toInt32(gz) & 0x7fff); }
// grade.ts:17
inline std::string gradeEndKey(double x, double z) {
  return std::to_string((long long)jsRound(x * 10)) + "," + std::to_string((long long)jsRound(z * 10));
}

// grade.ts:19
struct GradeSeg {
  double ax = 0, az = 0, bx = 0, bz = 0, ha = 0, hb = 0, half = 0; bool cut = false, below = false;
  // the carriageway's own half-width (no pavement)
  double road = 0;
  // a ramp's first / last segment: its corridor stops SQUARE at that end
  bool squareA = false, squareB = false;
};

using GradeCells = std::unordered_map<int32_t, std::vector<GradeSeg*>>;

/** read-only cell index (memory): the same lists in the same order, as one open-addressing table + one pointer pool (no node, vector header or small allocation per 10 m cell) */
struct GradeCellsFrozen {
  struct Slot { int32_t key = 0; uint32_t off = 0, n = 0; };  // n == 0: empty slot (a filed cell is never an empty list)
  std::vector<Slot> tab; std::vector<GradeSeg*> pool; uint32_t mask = 0;
  static uint32_t hash(int32_t k) { return (uint32_t)k * 2654435761u; }
  bool built() const { return !tab.empty(); }
  void build(const GradeCells& c) {
    size_t cap = 16; while (cap < c.size() * 3 / 2 + 1) cap <<= 1;
    tab.assign(cap, Slot()); mask = (uint32_t)cap - 1; pool.clear();
    size_t tot = 0; for (const auto& kv : c) tot += kv.second.size();
    pool.reserve(tot);
    for (const auto& kv : c) {
      uint32_t i = (hash(kv.first) >> 7) & mask;
      while (tab[i].n) i = (i + 1) & mask;
      tab[i] = {kv.first, (uint32_t)pool.size(), (uint32_t)kv.second.size()};
      pool.insert(pool.end(), kv.second.begin(), kv.second.end());
    }
  }
  void thaw(GradeCells& c) const { c.clear(); for (const Slot& s : tab) if (s.n) c[s.key].assign(pool.begin() + s.off, pool.begin() + s.off + s.n); }
  void clear() { std::vector<Slot>().swap(tab); std::vector<GradeSeg*>().swap(pool); mask = 0; }
  /** the cell's segments, or an empty range */
  std::pair<GradeSeg* const*, GradeSeg* const*> find(int32_t k) const {
    uint32_t i = (hash(k) >> 7) & mask;
    for (;;) { const Slot& s = tab[i]; if (!s.n) return {nullptr, nullptr}; if (s.key == k) return {pool.data() + s.off, pool.data() + s.off + s.n}; i = (i + 1) & mask; }
  }
};

// grade.ts:39 File a segment in every 10 m cell within `reach` of it (`out`: take it out of the same cells again)
inline void gradeFile(GradeCells& cells, GradeSeg* sg, double reach, bool out = false) {
  const double x0 = std::floor((jsMin(sg->ax, sg->bx) - reach) / 10);
  const double x1 = std::floor((jsMax(sg->ax, sg->bx) + reach) / 10);
  const double z0 = std::floor((jsMin(sg->az, sg->bz) - reach) / 10);
  const double z1 = std::floor((jsMax(sg->az, sg->bz) + reach) / 10);
  const double dx = sg->bx - sg->ax, dz = sg->bz - sg->az, l2 = jsOr1Eps(dx * dx + dz * dz);
  const double fr = reach + 5 * M_SQRT2, far = fr * fr;
  for (double gx = x0; gx <= x1; gx++) for (double gz = z0; gz <= z1; gz++) {
    const double cx = gx * 10 + 5, cz = gz * 10 + 5;
    const double t = jsMax(0, jsMin(1, ((cx - sg->ax) * dx + (cz - sg->az) * dz) / l2));
    const double ex = cx - sg->ax - dx * t, ez = cz - sg->az - dz * t;
    if (ex * ex + ez * ez > far) continue;
    const int32_t k = gradeCellKey(gx, gz);
    auto it = cells.find(k);
    if (out) {
      if (it != cells.end()) {
        auto& list = it->second;
        for (size_t i = 0; i < list.size(); i++) if (list[i] == sg) { list.erase(list.begin() + i); if (list.empty()) cells.erase(it); break; }
      }
    } else if (it != cells.end()) it->second.push_back(sg);
    else cells[k] = {sg};
  }
}

// grade.ts:59
class StreetGrade {
 public:
  struct Hit { double h = 0; bool cut = false, below = false; };
  /** (port) told of the box in which a street that came or went changes the levels: the heights kept there are forgotten (Terrain::changed) */
  std::function<void(double, double, double, double)> changed;
  void tell(const GradeSeg& g) const { if (changed) changed(std::min(g.ax, g.bx) - g.half, std::min(g.az, g.bz) - g.half, std::max(g.ax, g.bx) + g.half, std::max(g.az, g.bz) + g.half); }

  // grade.ts:71 File a street (idempotent by id). Bridges, tunnels and streets without heights have no corridor.
  // true when the street was filed (the levels changed: Terrain's height cache is forgotten)
  bool add(const PackedEdge& e) {
    const long long id = (long long)e.id;
    if (segsOf.count(id) || !e.heights || e.bridge || e.tunnel) return false;
    if (e.foot && e.ramp && e.surface == "wood") return false;   // (port) a boardwalk's ramp stands on posts (its deck is drawn by city_bridges): no bank of earth under it (Pier 39)
    thaw();
    auto& segs = segsOf[id];
    lastX = NAN;
    const double half = (e.foot ? e.width / 2 : e.width / 2 + jsMax(e.walk, 0.6)) + 0.3;
    const std::vector<double>& H = *e.heights;
    auto hAt = [&](size_t k) { return k < H.size() ? H[k] : std::numeric_limits<double>::quiet_NaN(); };
    for (size_t i = 2; i < e.points.size(); i += 2) {
      auto owned = std::make_unique<GradeSeg>();
      GradeSeg* sg = owned.get();
      sg->ax = e.points[i - 2]; sg->az = e.points[i - 1]; sg->bx = e.points[i]; sg->bz = i + 1 < e.points.size() ? e.points[i + 1] : NAN;
      sg->ha = hAt(i / 2 - 1); sg->hb = hAt(i / 2); sg->half = half; sg->cut = !!e.cut; sg->below = e.layer.value_or(0) < 0 && e.foot; sg->road = e.foot ? 0 : e.width / 2;
      // A ramp's corridor is its embankment's fill, and it ends SQUARE: the round cap spilled off the end of the embankment (Lincoln Blvd, 2026-10-03)
      if (e.ramp) { sg->squareA = i == 2; sg->squareB = i == e.points.size() - 2; }
      if (e.ramp && i == 2) rampEnds[gradeEndKey(sg->ax, sg->az)] += 1;
      if (e.ramp && i == e.points.size() - 2) rampEnds[gradeEndKey(sg->bx, sg->bz)] += 1;
      gradeFile(cells, sg, half + GRASS_MARGIN);
      gradeFile(tight, sg, half); tell(*sg);
      segs.push_back(std::move(owned));
    }
    return true;
  }

  // grade.ts:101 Take a street out again (City.forget). True when it was filed.
  bool remove(double idd) {
    const long long id = (long long)idd;
    auto it = segsOf.find(id);
    if (it == segsOf.end()) return false;
    thaw();
    std::vector<std::unique_ptr<GradeSeg>> segs = std::move(it->second);
    segsOf.erase(it);
    lastX = NAN;
    for (auto& up : segs) {
      GradeSeg* sg = up.get();
      gradeFile(cells, sg, sg->half + GRASS_MARGIN, true);
      gradeFile(tight, sg, sg->half, true); tell(*sg);
      for (int w = 0; w < 2; w++) {
        const bool on = w == 0 ? sg->squareA : sg->squareB;
        const double x = w == 0 ? sg->ax : sg->bx, z = w == 0 ? sg->az : sg->bz;
        if (!on) continue;
        const std::string k = gradeEndKey(x, z);
        auto r = rampEnds.find(k);
        const int n = (r == rampEnds.end() ? 0 : r->second) - 1;
        if (n > 0) rampEnds[k] = n;
        else rampEnds.erase(k);
      }
    }
    return true;
  }

  // grade.ts:120 The level of the street whose corridor (x, z) is in — the nearest, where two overlap — or null.
  std::optional<double> at(double x, double z) { const Hit* n = nearest(x, z); if (!n) return std::nullopt; return n->h; }

  // grade.ts:127 The level of a street in a CUT whose corridor (x, z) is in, or null
  std::optional<double> cutAt(double x, double z) {
    const Hit* n = nearest(x, z);
    if (n && n->cut) return n->h;
    return std::nullopt;
  }

  /** the ground over a street that lies open: its own level, run in from OPEN_FROM to OPEN_FULL metres of depth */
  double openAt(double x, double z, double raw) {
    const Hit* n = OPEN_CUTS ? nearest(x, z) : nullptr; if (!n || n->below) return raw; const double h = n->h, d = raw - h; if (d <= OPEN_FROM || d > OPEN_DEEP) return raw;
    if (const auto top = deckAt(x, z); top && *top > h + OPEN_UNDER) return raw;
    return d >= OPEN_FULL ? h : raw - (d - OPEN_FROM) / (OPEN_FULL - OPEN_FROM) * OPEN_FULL;
  }

  // grade.ts:138 The HIGHEST road surface over (x, z): every carriageway that covers the point. Null off every carriageway.
  std::optional<double> deckAt(double x, double z) const {
    const Span sp = spanOf(tight, tightF, gradeCellKey(std::floor(x / 10), std::floor(z / 10)));
    if (sp.first == sp.second) return std::nullopt;
    std::optional<double> best;
    for (const GradeSeg* const* pp = sp.first; pp != sp.second; ++pp) { const GradeSeg* sg = *pp;
      if (sg->road <= 0) continue;
      const double dx = sg->bx - sg->ax, dz = sg->bz - sg->az, l2 = jsOr1Eps(dx * dx + dz * dz);
      const double t = jsMax(0, jsMin(1, ((x - sg->ax) * dx + (z - sg->az) * dz) / l2));
      const double ex = x - sg->ax - dx * t, ez = z - sg->az - dz * t;
      if (ex * ex + ez * ez > sg->road * sg->road) continue;
      const double h = sg->ha + (sg->hb - sg->ha) * t;
      if (!best || h > *best) best = h;
    }
    return best;
  }

  // grade.ts:161 Raw ground for a park's grass, kept under the streets beside it
  double grassAt(double x, double z, double raw) const {
    const Span sp = spanOf(cells, cellsF, gradeCellKey(std::floor(x / 10), std::floor(z / 10)));
    if (sp.first == sp.second) return raw;
    double h = raw;
    for (const GradeSeg* const* pp = sp.first; pp != sp.second; ++pp) { const GradeSeg* sg = *pp;
      if (sg->cut) continue;
      const double dx = sg->bx - sg->ax, dz = sg->bz - sg->az, l2 = jsOr1Eps(dx * dx + dz * dz);
      const double t = jsMax(0, jsMin(1, ((x - sg->ax) * dx + (z - sg->az) * dz) / l2));
      const double ex = x - sg->ax - dx * t, ez = z - sg->az - dz * t;
      const double d = std::sqrt(ex * ex + ez * ez) - sg->half;
      if (d > GRASS_MARGIN) continue;
      const double cap = sg->ha + (sg->hb - sg->ha) * t - GRASS_DROP + jsMax(0, d) * GRASS_SLOPE;
      if (cap < h) h = cap;
    }
    return h;
  }

  /** memory: once every street is filed, keep the cell lists in the compact read-only form (queries identical; add/remove thaw it again) */
  void freeze() {
    if (cellsF.built() || (cells.empty() && tight.empty())) return;
    cellsF.build(cells); tightF.build(tight);
    GradeCells().swap(cells); GradeCells().swap(tight);
  }
  void thaw() { if (!cellsF.built()) return; cellsF.thaw(cells); tightF.thaw(tight); cellsF.clear(); tightF.clear(); }

 private:
  using Span = std::pair<GradeSeg* const*, GradeSeg* const*>;
  static Span spanOf(const GradeCells& m, const GradeCellsFrozen& f, int32_t k) {
    if (f.built()) return f.find(k);
    auto it = m.find(k);
    if (it == m.end()) return {nullptr, nullptr};
    return {it->second.data(), it->second.data() + it->second.size()};
  }
  // grade.ts:62
  GradeCells cells;
  GradeCellsFrozen cellsF, tightF;
  // grade.ts:65
  GradeCells tight;
  // grade.ts:67 each filed street's segments, by id
  std::unordered_map<long long, std::vector<std::unique_ptr<GradeSeg>>> segsOf;
  // grade.ts:69 how many ramp edges end at each point
  std::unordered_map<std::string, int> rampEnds;

  // grade.ts:180 the last question and its answer
  double lastX = NAN, lastZ = NAN;
  const Hit* last = nullptr;
  Hit hit;

  // grade.ts:184
  const Hit* nearest(double x, double z) {
    if (x == lastX && z == lastZ) return last;
    lastX = x;
    lastZ = z;
    return (last = nearestNow(x, z));
  }

  int rampEndCount(double x, double z) const {
    auto r = rampEnds.find(gradeEndKey(x, z));
    return r == rampEnds.end() ? 0 : r->second;
  }

  static double blend(double own, const std::array<std::array<double, 2>, 12>& by, int n) {
    double s = 0, w = 0, off = 0; for (int i = 0; i < n; i++) { const double d = std::fabs(by[i][0] - own); if (d > BLEND_MOST) continue; off = std::max(off, d); const double q = by[i][1] * by[i][1] * (d > BLEND_END ? (BLEND_MOST - d) / (BLEND_MOST - BLEND_END) : 1); s += q * by[i][0]; w += q; }
    if (off <= BLEND_FROM || w <= 0) return own; return own + (s / w - own) * std::min(1.0, (off - BLEND_FROM) / (BLEND_FULL - BLEND_FROM));
  }

  // grade.ts:194
  const Hit* nearestNow(double x, double z) {
    const Span sp = spanOf(tight, tightF, gradeCellKey(std::floor(x / 10), std::floor(z / 10)));
    if (sp.first == sp.second) return nullptr;
    double bestH = 0;
    bool bestCut = false;
    double bd2 = INFINITY;
    // a carriageway covering the point wins over any nearer footway (FOOT_YIELDS)
    double roadH = 0; bool roadCut = false; double roadD2 = INFINITY; bool bestBelow = false; std::array<std::array<double, 2>, 12> by; int nBy = 0;
    for (const GradeSeg* const* pp = sp.first; pp != sp.second; ++pp) {
      const GradeSeg* sg = *pp;
      const double dx = sg->bx - sg->ax;
      const double dz = sg->bz - sg->az;
      const double l2 = jsOr1Eps(dx * dx + dz * dz);
      const double u = ((x - sg->ax) * dx + (z - sg->az) * dz) / l2;
      if (u < 0 && sg->squareA && rampEndCount(sg->ax, sg->az) < 2) continue;
      if (u > 1 && sg->squareB && rampEndCount(sg->bx, sg->bz) < 2) continue;
      const double t = u < 0 ? 0 : u > 1 ? 1 : u;
      const double ex = x - sg->ax - dx * t, ez = z - sg->az - dz * t;
      const double d2 = ex * ex + ez * ez;
      if (d2 > sg->half * sg->half) continue;
      if (FOOT_YIELDS && sg->road > 0) {
        if (d2 < roadD2) { roadD2 = d2; roadH = sg->ha + (sg->hb - sg->ha) * t; roadCut = sg->cut; }
        if (nBy < (int)by.size()) by[nBy++] = {sg->ha + (sg->hb - sg->ha) * t, 1 - std::sqrt(d2) / sg->half};
        continue;
      }
      if (d2 >= bd2) continue;
      bd2 = d2;
      bestH = sg->ha + (sg->hb - sg->ha) * t;
      bestCut = sg->cut; bestBelow = sg->below;
    }
    if (roadD2 < INFINITY) { bestH = roadH; bestCut = roadCut; bestBelow = false; if (nBy > 1) bestH = blend(roadH, by, nBy); }
    else if (bd2 == INFINITY) return nullptr;
    hit.h = bestH; hit.cut = bestCut; hit.below = bestBelow;
    return &hit;
  }
};

}  // namespace geo
