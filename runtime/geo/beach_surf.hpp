// beach_surf.hpp — src/render/beach-surf.ts: the coastline runs inside the beach zones (beachRuns, :366) and the beach face they give the ground
// (shoreRamp, :432, set as Terrain::shore; game.ts:661). The surf strip itself (beachSurfLayer, shader) is not here. Line by line, TS names kept.
#pragma once
#include "tune.hpp"
#include <algorithm>
#include <cmath>
#include <functional>
#include <limits>
#include <memory>
#include <cstdint>
#include <string>
#include <vector>
#include "jsnum.hpp"
#include "json.hpp"

namespace geo {
namespace beachsurf {

struct P { double x, z; };
// beach-surf.ts:33 a stretch of coastline, sampled every STEP metres
struct Run { std::vector<P> pts; std::vector<double> nx, nz; double u0 = 0; bool rock = false; };
struct Zone { std::vector<double> ring; double bbox[4] = {0, 0, 0, 0}; std::string water; };  // zones.ts: local metres, flat x,z ring; props.water
struct SeaRing { std::vector<P> ring; std::vector<std::vector<P>> holes; };
struct Box { double x0, x1, z0, z1; };
TUNE(double, STEP, 4);  // :54

inline bool inRingFlat(const std::vector<double>& r, double x, double z) {  // zones.ts:53
  bool o = false;
  for (size_t i = 0, j = r.size() - 2; i < r.size(); j = i, i += 2)
    if ((r[i + 1] > z) != (r[j + 1] > z) && x < ((r[j] - r[i]) * (z - r[i + 1])) / (r[j + 1] - r[i + 1]) + r[i]) o = !o;
  return o;
}

// beach-surf.ts:366 (kind: "beach" | "waves"; box: nullptr = TS undefined)
inline std::vector<Run> beachRuns(const std::vector<Zone>& zones, const std::vector<SeaRing>& seaRings, const Box* box = nullptr, const std::string& kind = "beach") {
  std::vector<const Zone*> beach;
  for (const Zone& z : zones) if (z.water == kind) beach.push_back(&z);
  if (beach.empty()) return {};
  auto inBeach = [&](double x, double z) {
    for (const Zone* zn : beach) if (x >= zn->bbox[0] && x <= zn->bbox[2] && z >= zn->bbox[1] && z <= zn->bbox[3] && inRingFlat(zn->ring, x, z)) return true;
    return false;
  };
  auto onBox = [&](const P& a, const P& b) {
    if (!box) return false;
    const double t[4][3] = {{a.x, b.x, box->x0}, {a.x, b.x, box->x1}, {a.z, b.z, box->z0}, {a.z, b.z, box->z1}};
    for (auto& q : t) if (std::fabs(q[0] - q[2]) < 0.75 && std::fabs(q[1] - q[2]) < 0.75) return true;
    return false;
  };
  auto inside = [](const std::vector<P>& r, double x, double z) {
    bool o = false;
    for (size_t i = 0, j = r.size() - 1; i < r.size(); j = i++)
      if ((r[i].z > z) != (r[j].z > z) && x < ((r[j].x - r[i].x) * (z - r[i].z)) / (r[j].z - r[i].z) + r[i].x) o = !o;
    return o;
  };
  auto isSea = [&](double x, double z) {
    for (const SeaRing& s : seaRings) {
      if (!inside(s.ring, x, z)) continue;
      bool inHole = false;
      for (const auto& h : s.holes) if (inside(h, x, z)) { inHole = true; break; }
      if (!inHole) return true;
    }
    return false;
  };
  std::vector<Run> runs;
  for (const SeaRing& s : seaRings) {
    std::vector<const std::vector<P>*> rings{&s.ring};
    for (const auto& h : s.holes) rings.push_back(&h);
    for (const std::vector<P>* rp : rings) {
      const std::vector<P>& ring = *rp;
      std::vector<P> cur;
      auto flush = [&]() {
        if (cur.size() < 2) { cur.clear(); return; }
        std::vector<P> pts{cur[0]};
        double carry = 0;
        for (size_t i = 1; i < cur.size(); i++) {
          const P a = cur[i - 1], b = cur[i];
          const double L = std::hypot(b.x - a.x, b.z - a.z);
          double t = STEP - carry;
          while (t < L) { pts.push_back({a.x + (b.x - a.x) * (t / L), a.z + (b.z - a.z) * (t / L)}); t += STEP; }
          carry = L - (t - STEP);
        }
        const P last = cur.back();
        if (std::hypot(last.x - pts.back().x, last.z - pts.back().z) > 0.5) pts.push_back(last);
        if (pts.size() < 3) { cur.clear(); return; }
        std::vector<double> nx, nz;
        for (size_t i = 0; i < pts.size(); i++) {
          const P a = pts[i > 0 ? i - 1 : 0], b = pts[std::min(pts.size() - 1, i + 1)];
          double L = std::hypot(b.x - a.x, b.z - a.z); if (L == 0) L = 1;
          nx.push_back(-(b.z - a.z) / L); nz.push_back((b.x - a.x) / L);
        }
        int vote = 0;
        const size_t stp = std::max<size_t>(1, (size_t)std::floor((double)pts.size() / 15));
        for (size_t i = 0; i < pts.size(); i += stp) vote += isSea(pts[i].x + nx[i] * 12, pts[i].z + nz[i] * 12) ? 1 : -1;
        if (vote < 0) for (size_t i = 0; i < pts.size(); i++) { nx[i] = -nx[i]; nz[i] = -nz[i]; }
        Run r; r.pts = std::move(pts); r.nx = std::move(nx); r.nz = std::move(nz);
        r.u0 = jsRound(r.pts[0].x * 0.37 + r.pts[0].z * 0.61); r.rock = kind == "waves";
        runs.push_back(std::move(r));
        cur.clear();
      };
      for (size_t i = 0; i < ring.size(); i++) {
        const P a = ring[i], b = ring[(i + 1) % ring.size()];
        const bool ok = inBeach((a.x + b.x) / 2, (a.z + b.z) / 2) && !onBox(a, b);
        if (ok) { if (cur.empty()) cur.push_back(a); cur.push_back(b); } else flush();
      }
      flush();
    }
  }
  return runs;
}

// beach-surf.ts:432 THE BEACH FACE: the ground lowered onto a beach of 1 in 20 that meets the sea at the waterline (empty function = TS null)
using Ramp = std::function<double(double, double, double)>;
inline Ramp shoreRamp(const std::vector<Run>& runs, double sea) {
  if (runs.empty()) return nullptr;
  const double LAND = 90, SEA = 40, SLOPE = 0.05, CELL = 20;
  struct Q { double x, z, nx, nz, w; };
  std::vector<Q> pts;
  double x0 = std::numeric_limits<double>::infinity(), x1 = -x0, z0 = x0, z1 = -x0;
  for (const Run& r : runs) {
    std::vector<double> lens{0};
    for (size_t i = 1; i < r.pts.size(); i++) lens.push_back(lens[i - 1] + std::hypot(r.pts[i].x - r.pts[i - 1].x, r.pts[i].z - r.pts[i - 1].z));
    const double total = lens.back();
    for (size_t i = 0; i < r.pts.size(); i++) {
      const double along = lens[i];
      const P p = r.pts[i];
      const double w = std::max(0.0, std::min({1.0, along / 40, (total - along) / 40}));
      pts.push_back({p.x, p.z, r.nx[i], r.nz[i], w});
      x0 = std::min(x0, p.x); x1 = std::max(x1, p.x); z0 = std::min(z0, p.z); z1 = std::max(z1, p.z);
    }
  }
  x0 -= LAND; x1 += LAND; z0 -= LAND; z1 += LAND;
  const int reach = (int)std::ceil(LAND / CELL);
  const int i0 = (int)std::floor(x0 / CELL), j0 = (int)std::floor(z0 / CELL);
  const int cols = (int)std::floor(x1 / CELL) - i0 + 1, rows = (int)std::floor(z1 / CELL) - j0 + 1;
  auto cells = std::make_shared<std::vector<std::vector<Q>>>((size_t)cols * rows);
  for (const Q& q : pts) {
    const int ci = (int)std::floor(q.x / CELL) - i0, cj = (int)std::floor(q.z / CELL) - j0;
    for (int j = std::max(0, cj - reach); j <= std::min(rows - 1, cj + reach); j++)
      for (int i = std::max(0, ci - reach); i <= std::min(cols - 1, ci + reach); i++) (*cells)[(size_t)j * cols + i].push_back(q);
  }
  return [=](double x, double z, double h) -> double {
    if (x < x0 || x > x1 || z < z0 || z > z1 || h < sea - 2) return h;
    const auto& list = (*cells)[(size_t)((int)std::floor(z / CELL) - j0) * cols + ((int)std::floor(x / CELL) - i0)];
    if (list.empty()) return h;
    double best = std::numeric_limits<double>::infinity(); const Q* nearQ = nullptr;
    for (const Q& q : list) {
      const double d2 = (q.x - x) * (q.x - x) + (q.z - z) * (q.z - z);
      if (d2 < best) { best = d2; nearQ = &q; }
    }
    if (!nearQ || best > LAND * LAND) return h;
    const double s = (x - nearQ->x) * nearQ->nx + (z - nearQ->z) * nearQ->nz;
    if (s > SEA || s < -LAND) return h;
    const double beachH = sea - 0.12 - s * SLOPE;
    if (beachH >= h) return h;
    const double w = nearQ->w * (s < -LAND + 20 ? (s + LAND) / 20 : 1);
    return h + (beachH - h) * w;
  };
}

// beach-surf.ts:490 THE SEABED: inside the sea's rings, off the sandy beaches, the ground held at least SEABED_DEPTH under the sea
// (the data's offshore sandbars stood dry, and the water is not drawn over dry ground: city.ts dropDryWater). Never raises.
TUNE(double, SEABED_DEPTH, 2.5);   // :499 m under the sea the seabed is held, once SEABED_BLEND m out
TUNE(double, SEABED_BLEND, 60);    // :500 m in from the coastline over which the allowance falls to the full depth
TUNE(double, SEABED_LIFT, 4);      // :501 m over the sea the ground may stand at the coastline itself
TUNE(double, SEABED_REACH, 400);   // :502 m from a beach's coastline the seabed is held, at most
TUNE(double, SEABED_FADE, 100);    // :503 the last stretch of the reach, where the hold fades back to the data
TUNE(double, SEABED_END, 150);     // :504 along each end of a beach's run, the hold fades out
TUNE(double, SEABED_CELL, 32);

// beach-surf.ts:605 even-odd test of a ring
inline bool insideRing(const std::vector<P>& r, double x, double z) {
  bool o = false;
  for (size_t i = 0, j = r.size() - 1; i < r.size(); j = i++)
    if ((r[i].z > z) != (r[j].z > z) && x < ((r[j].x - r[i].x) * (z - r[i].z)) / (r[j].z - r[i].z) + r[i].x) o = !o;
  return o;
}

// beach-surf.ts:507 (empty function = TS null). All tables built here; the closure only reads (tiles' heights are asked off-thread)
inline Ramp seaClamp(const std::vector<SeaRing>& seaRings, double sea, const std::vector<Run>& runs) {
  if (seaRings.empty() || runs.empty()) return nullptr;
  const double CELL = SEABED_CELL, R = SEABED_BLEND;
  double x0 = std::numeric_limits<double>::infinity(), x1 = -x0, z0 = x0, z1 = -x0;
  for (const Run& r : runs) for (const P& p : r.pts) { x0 = std::min(x0, p.x); x1 = std::max(x1, p.x); z0 = std::min(z0, p.z); z1 = std::max(z1, p.z); }
  x0 -= SEABED_REACH; x1 += SEABED_REACH; z0 -= SEABED_REACH; z1 += SEABED_REACH;
  const int i0 = (int)std::floor(x0 / CELL), j0 = (int)std::floor(z0 / CELL);
  const int cols = (int)std::floor(x1 / CELL) - i0 + 1, rows = (int)std::floor(z1 / CELL) - j0 + 1, pc = cols + 1;
  // :515 the hold at the grid's posts, from the distance to the nearest beach coastline point and that point's run-end fade
  const int reachC = (int)std::ceil(SEABED_REACH / CELL) + 1;
  std::vector<double> nearD((size_t)pc * (rows + 1), std::numeric_limits<double>::infinity()), endW((size_t)pc * (rows + 1), 0);
  for (const Run& r : runs) {
    double total = 0;
    for (size_t n = 1; n < r.pts.size(); n++) total += std::hypot(r.pts[n].x - r.pts[n - 1].x, r.pts[n].z - r.pts[n - 1].z);
    double along = 0;
    for (size_t n = 0; n < r.pts.size(); n++) {
      const P p = r.pts[n];
      if (n) along += std::hypot(p.x - r.pts[n - 1].x, p.z - r.pts[n - 1].z);
      const double ew = std::max(0.0, std::min({1.0, along / SEABED_END, (total - along) / SEABED_END}));
      const int pi = (int)jsRound(p.x / CELL) - i0, pj = (int)jsRound(p.z / CELL) - j0;
      for (int j = std::max(0, pj - reachC); j <= std::min(rows, pj + reachC); j++)
        for (int i = std::max(0, pi - reachC); i <= std::min(cols, pi + reachC); i++) {
          const double d = std::hypot((i + i0) * CELL - p.x, (j + j0) * CELL - p.z); const size_t k = (size_t)j * pc + i;
          if (d < SEABED_REACH && d < nearD[k]) { nearD[k] = d; endW[k] = ew; }
        }
    }
  }
  auto post = std::make_shared<std::vector<double>>((size_t)pc * (rows + 1), 0.0);
  for (size_t k = 0; k < post->size(); k++) {
    if (nearD[k] == std::numeric_limits<double>::infinity()) continue;
    const double t = std::max(0.0, std::min(1.0, (SEABED_REACH - nearD[k]) / SEABED_FADE)), e = endW[k];
    (*post)[k] = t * t * (3 - 2 * t) * e * e * (3 - 2 * e);
  }
  // :549 the coastline's segments near the grid, and each cell's within R of it
  auto seg = std::make_shared<std::vector<double>>();
  auto cells = std::make_shared<std::vector<std::vector<int>>>((size_t)cols * rows);
  for (const SeaRing& s : seaRings) {
    std::vector<const std::vector<P>*> rs{&s.ring}; for (const auto& h : s.holes) rs.push_back(&h);
    for (const auto* ring : rs) for (size_t n = 0; n < ring->size(); n++) {
      const P a = (*ring)[n], b = (*ring)[(n + 1) % ring->size()];
      const int ci0 = std::max(0, (int)std::floor((std::min(a.x, b.x) - R) / CELL) - i0), ci1 = std::min(cols - 1, (int)std::floor((std::max(a.x, b.x) + R) / CELL) - i0);
      const int cj0 = std::max(0, (int)std::floor((std::min(a.z, b.z) - R) / CELL) - j0), cj1 = std::min(rows - 1, (int)std::floor((std::max(a.z, b.z) + R) / CELL) - j0);
      if (ci0 > ci1 || cj0 > cj1) continue;
      const int k = (int)seg->size();
      seg->insert(seg->end(), {a.x, a.z, b.x, b.z});
      for (int j = cj0; j <= cj1; j++) for (int i = ci0; i <= ci1; i++) (*cells)[(size_t)j * cols + i].push_back(k);
    }
  }
  // :566 each held cell's middle: in the sea or not
  auto mid = std::make_shared<std::vector<uint8_t>>((size_t)cols * rows, 0);
  for (int j = 0; j < rows; j++) for (int i = 0; i < cols; i++) {
    const size_t k = (size_t)j * pc + i;
    if (!((*post)[k] > 0 || (*post)[k + 1] > 0 || (*post)[k + pc] > 0 || (*post)[k + pc + 1] > 0)) continue;
    const double mx = (i + i0 + 0.5) * CELL, mz = (j + j0 + 0.5) * CELL;
    for (const SeaRing& s : seaRings) {
      if (!insideRing(s.ring, mx, mz)) continue;
      bool inHole = false; for (const auto& h : s.holes) if (insideRing(h, mx, mz)) { inHole = true; break; }
      if (!inHole) { (*mid)[(size_t)j * cols + i] = 1; break; }
    }
  }
  return [=](double x, double z, double h) -> double {
    if (h <= sea - SEABED_DEPTH || x < x0 || x > x1 || z < z0 || z > z1) return h;
    const int ci = (int)std::floor(x / CELL) - i0, cj = (int)std::floor(z / CELL) - j0;
    if (ci < 0 || cj < 0 || ci >= cols || cj >= rows) return h;
    const double fx = x / CELL - (ci + i0), fz = z / CELL - (cj + j0); const size_t k = (size_t)cj * pc + ci;
    const auto& pw = *post;
    const double hold = (pw[k] * (1 - fx) + pw[k + 1] * fx) * (1 - fz) + (pw[k + pc] * (1 - fx) + pw[k + pc + 1] * fx) * fz;
    if (hold <= 0) return h;
    const size_t c = (size_t)cj * cols + ci; const double mx = (ci + i0 + 0.5) * CELL, mz = (cj + j0 + 0.5) * CELL;
    bool wet = (*mid)[c] == 1; double d = R;
    const auto& S = *seg;
    for (int s : (*cells)[c]) {
      const double ax = S[s], az = S[s + 1], ex = S[s + 2] - ax, ez = S[s + 3] - az, L = ex * ex + ez * ez;
      const double t = L > 0 ? std::max(0.0, std::min(1.0, ((x - ax) * ex + (z - az) * ez) / L)) : 0;
      d = std::min(d, std::hypot(ax + ex * t - x, az + ez * t - z));
      // :588 does the cell's middle -> point cross this segment (half-open on both)
      const double rx = x - mx, rz = z - mz, den = rx * ez - rz * ex;
      if (den != 0) {
        const double u = ((ax - mx) * ez - (az - mz) * ex) / den, v = ((ax - mx) * rz - (az - mz) * rx) / den;
        if (u >= 0 && u < 1 && v >= 0 && v < 1) wet = !wet;
      }
    }
    if (!wet) return h;
    const double q = std::min(1.0, d / R), w = q * q * (3 - 2 * q);
    const double bed = sea + SEABED_LIFT * (1 - w) - SEABED_DEPTH * w;
    return h > bed ? h + (bed - h) * hold : h;
  };
}

// beach-surf.ts:614 the ground's shore: a beach's face, then the seabed held under the sea (empty: neither)
inline Ramp seaShore(const std::vector<Run>& runs, const std::vector<SeaRing>& seaRings, double sea) {
  Ramp ramp = shoreRamp(runs, sea), bed = seaClamp(seaRings, sea, runs);
  if (!ramp || !bed) return ramp ? ramp : bed;
  return [ramp, bed](double x, double z, double h) { return bed(x, z, ramp(x, z, h)); };
}

// ---- beach-surf.ts:526 beachSurfLayer.build: the surf strip (and the rocks' spray ribbon) of the coastline points whose segment's middle is in `rect` ----
// beach-surf.ts:39 the strip's rows across the shore, metres from the waterline (seaward positive)
inline const std::vector<double>& surfRows() {
  static const std::vector<double> r = [] {
    std::vector<double> o{-14, -11, -8.5, -6.5, -5, -3.8, -2.8, -2, -1.3, -0.6, 0};
    for (double d = 0.8; d <= 90; d += d < 12 ? 0.8 : 1.2) o.push_back(jsRound(d * 10) / 10);
    for (double d : {95, 102, 110, 120, 132, 145, 160}) o.push_back(d);
    return o;
  }();
  return r;
}
// :47 on the rocks: no rows up the land, and not so far out
inline const std::vector<double>& rockRows() {
  static const std::vector<double> r = [] { std::vector<double> o; for (double d : surfRows()) if (d >= 0 && d <= 62) o.push_back(d); return o; }();
  return r;
}
TUNE(double, SPRAY_H, 7); TUNE(double, SPRAY_OUT, 0.6); TUNE(double, SPRAY_LEAN, 2.5);  // :49-51
struct SurfMesh { std::vector<double> pos, uvs, cols; std::vector<uint32_t> idx; };
struct SurfTile { SurfMesh surf, spray; };  // surf: 'beachSurf:<x0>,<z0>' (group 3, alphaIndex 1); spray: 'rockSpray:<x0>,<z0>' (group 3, alphaIndex 2)
/** (port) water behind a wall that OSM's coastline takes for the sea: no surf, no spray in it. Centre, half sizes (local metres, San Francisco). */
struct Calm { double x, z, hx, hz; };
inline constexpr Calm CALM[] = {{-9009, -1429, 39, 80}};   // the Sutro Baths' pools, their sea wall counted in
inline bool calm(double x, double z) { for (const Calm& c : CALM) if (std::fabs(x - c.x) < c.hx && std::fabs(z - c.z) < c.hz) return true; return false; }
inline SurfTile surfTile(const std::vector<Run>& runs, double rx0, double rz0, double rx1, double rz1, const std::function<double(double, double)>& rawHeightAt, double sea) {
  SurfTile o;
  auto& pos = o.surf.pos; auto& uvs = o.surf.uvs; auto& cols = o.surf.cols; auto& idx = o.surf.idx;
  auto& sp = o.spray.pos; auto& suv = o.spray.uvs; auto& scol = o.spray.cols; auto& sidx = o.spray.idx;
  for (const Run& run : runs) {
    const auto& pts = run.pts; const auto& nx = run.nx; const auto& nz = run.nz;
    const std::vector<double>& rows = run.rock ? rockRows() : surfRows();
    const size_t nR = rows.size();
    // along-shore metres, and a fade over the run's first and last 40 m (a zone's edge is not a shore's end)
    std::vector<double> us{run.u0};
    for (size_t i = 1; i < pts.size(); i++) us.push_back(us[i - 1] + std::hypot(pts[i].x - pts[i - 1].x, pts[i].z - pts[i - 1].z));
    const double total = us.back() - run.u0;
    for (size_t i = 0; i + 1 < pts.size(); i++) {
      const double mx = (pts[i].x + pts[i + 1].x) / 2, mz = (pts[i].z + pts[i + 1].z) / 2;
      if (mx < rx0 || mx >= rx1 || mz < rz0 || mz >= rz1) continue;
      const uint32_t base = (uint32_t)(pos.size() / 3);
      for (size_t k : {i, i + 1}) {
        const double along = us[k] - run.u0;
        const double fade = jsMin(1, jsMin(along / 40, (total - along) / 40));
        for (double d : rows) {
          const double x = pts[k].x + nx[k] * d, z = pts[k].z + nz[k] * d;
          // on the sand: lying on it; out at sea: at the water's level, where the occluder is held under
          const double ground = rawHeightAt(x, z);
          const double y = d <= 0 ? jsMax(ground, sea) + 0.07 : sea + 0.07;
          pos.insert(pos.end(), {x, y, z});
          uvs.insert(uvs.end(), {us[k], d});
          cols.insert(cols.end(), {jsMax(0, fade), run.rock ? 1.0 : 0.0, 0, 1});
        }
        if (run.rock) {
          const double x = pts[k].x + nx[k] * SPRAY_OUT, z = pts[k].z + nz[k] * SPRAY_OUT;
          sp.insert(sp.end(), {x, sea, z, x + nx[k] * SPRAY_LEAN, sea + SPRAY_H, z + nz[k] * SPRAY_LEAN});
          suv.insert(suv.end(), {us[k], 0, us[k], 1});
          scol.insert(scol.end(), {jsMax(0, fade), 0, 0, 1, jsMax(0, fade), 0, 0, 1});
        }
      }
      if (run.rock && !calm(mx, mz)) {
        const uint32_t sb = (uint32_t)(sp.size() / 3) - 4;
        sidx.insert(sidx.end(), {sb, sb + 1, sb + 3, sb, sb + 3, sb + 2});
      }
      for (uint32_t r = 0; r + 1 < nR; r++) {
        const double off = (rows[r] + rows[r + 1]) / 2; if (calm(mx + (nx[i] + nx[i + 1]) / 2 * off, mz + (nz[i] + nz[i + 1]) / 2 * off)) continue;
        const uint32_t a = base + r, b = base + r + 1, c = base + (uint32_t)nR + r + 1, e = base + (uint32_t)nR + r;
        idx.insert(idx.end(), {a, b, c, a, c, e});
      }
    }
  }
  if (idx.empty()) return SurfTile{};  // (TS: `if (!idx.length) return []`, the spray too)
  return o;
}

// game.ts:655 the beach face from a v3 index (adapt.ts:32 sea = -datumMsl; legacy.water's sea rings; adapt.ts:41 zones cm -> metres; the index's box).
// One helper for both terrains the port builds from the index (City, CityData), so they stand on the same beach. Empty = no sea / no beach.
inline double indexSea(const Json& index, bool& has) {  // adapt.ts:32
  has = true;
  if (index["sea"].type == Json::Num) return index["sea"].n;
  if (index["datumMsl"].type == Json::Num) return -index["datumMsl"].n;
  has = false; return 0;
}
struct IndexShore { bool has = false; double sea = 0; std::vector<SeaRing> seaRings; std::vector<Zone> zones; Box box{}; bool hasBox = false;
  std::vector<Run> runs(const std::string& kind) const { return has && !seaRings.empty() ? beachRuns(zones, seaRings, hasBox ? &box : nullptr, kind) : std::vector<Run>{}; } };
inline IndexShore indexShore(const Json& index) {
  IndexShore o; o.sea = indexSea(index, o.has);
  if (!o.has) return o;
  auto pts = [](const Json& f) { std::vector<P> r; for (size_t i = 0; i + 1 < f.a.size(); i += 2) r.push_back({f.a[i].n, f.a[i + 1].n}); return r; };
  for (const Json& a : index["legacy"]["water"].a) {  // game.ts:655 wholeWater(pkg).filter(a => a.sea)
    if (!(a["sea"].type == Json::Bool && a["sea"].b)) continue;
    SeaRing s; s.ring = pts(a["ring"]); for (const Json& h : a["holes"].a) s.holes.push_back(pts(h)); o.seaRings.push_back(std::move(s));
  }
  for (const Json& zn : index["zones"].a) {  // map/adapt.ts:41 zones: ring cm -> metres (only those with props.water matter here)
    if (zn["props"]["water"].type != Json::Str) continue;
    Zone z; z.water = zn["props"]["water"].s;
    for (const Json& v : zn["ring"].a) z.ring.push_back(v.n / 100);
    double x0 = 1e30, z0 = 1e30, x1 = -1e30, z1 = -1e30;
    for (size_t i = 0; i + 1 < z.ring.size(); i += 2) { x0 = std::min(x0, z.ring[i]); x1 = std::max(x1, z.ring[i]); z0 = std::min(z0, z.ring[i + 1]); z1 = std::max(z1, z.ring[i + 1]); }
    z.bbox[0] = x0; z.bbox[1] = z0; z.bbox[2] = x1; z.bbox[3] = z1;
    o.zones.push_back(std::move(z));
  }
  const Json& bj = index["box"]; o.hasBox = bj.type == Json::Obj;
  if (o.hasBox) o.box = {bj["x0"].n, bj["x1"].n, bj["z0"].n, bj["z1"].n};
  return o;
}
// game.ts:662 the beach face and the seabed off it (null: no sea, or no beach)
inline Ramp shoreFromIndex(const Json& index) {
  const IndexShore s = indexShore(index);
  return s.has ? seaShore(s.runs("beach"), s.seaRings, s.sea) : nullptr;
}
// game.ts:992 the runs the surf is drawn along: the sandy beaches' then the rocky shores' (`water: 'waves'`)
inline std::vector<Run> surfRunsFromIndex(const IndexShore& s) {
  std::vector<Run> r = s.runs("beach"), w = s.runs("waves");
  r.insert(r.end(), w.begin(), w.end());
  return r;
}

}  // namespace beachsurf
}  // namespace geo
