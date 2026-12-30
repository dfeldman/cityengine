// stairs.hpp — port of src/render/stairs.ts (public stairways as stairs: the TileLayer `stairsLayer`, kerbTrim, keepOffRoads). Line-by-line, `// stairs.ts:<line>`.
// The NAMED / quay stairs (stairs.ts:150-180) are built whole by landmarks/stairway.hpp (+ the SF Lyon Street decorator, sf_lyon_steps.hpp) through the `special` hook:
// parts.hpp clashes with the layer headers (ClockOpts, simplifyRing), so the host (landmarks_port.cpp / stairs_test.cpp) supplies it.
#pragma once
#include "tune.hpp"
#include <algorithm>
#include <cmath>
#include <functional>
#include <optional>
#include <set>
#include <string>
#include <vector>
#include "city_state.hpp"
#include "landmarks/models.hpp"
#include "layers.hpp"
#include "mesh_builder.hpp"
#include "quay_steps.hpp"

namespace geo {
namespace stairs {

using Rgb = std::array<double, 3>;
constexpr Rgb CONCRETE{0.68, 0.67, 0.64}, NOSING{0.58, 0.57, 0.55}, RAIL{0.2, 0.22, 0.2};
TUNE(double, TREAD, 0.32); TUNE(double, RISER, 0.17);
constexpr bool STONE_STEPS = true;
constexpr Rgb STONE_TREAD{0.42, 0.41, 0.39}, STONE_NOSE{0.33, 0.32, 0.31}, SETTS_TREAD{0.38, 0.36, 0.33};
constexpr Rgb ASHLAR_CHEEK{0.52, 0.5, 0.46}, ASHLAR_COPE{0.58, 0.56, 0.52};
TUNE(double, CROSS_LIFT_MAX, 0.9); TUNE(double, CHEEK_PROBE, 0.8); TUNE(double, CHEEK_RETAIN_MAX, 2.5);
constexpr double PITCH_MIN = 0.26, PITCH_MAX = 2.4, RISER_MIN = 0.06, RISER_MAX = 0.2;
TUNE(double, RAMP_SHARE, 0.45); TUNE(double, RAMP_MAX, 1.5); TUNE(double, PAS_DANE_MIN, 0.7);
constexpr Rgb TRAIL_EARTH{0.34, 0.28, 0.2}, TRAIL_TIMBER{0.33, 0.24, 0.16};
constexpr Rgb RAINBOW[8] = {{0.62, 0.16, 0.5}, {0.85, 0.15, 0.15}, {0.93, 0.45, 0.12}, {0.95, 0.8, 0.15}, {0.6, 0.8, 0.15}, {0.15, 0.6, 0.3}, {0.15, 0.7, 0.7}, {0.15, 0.35, 0.85}};
constexpr Rgb PAINTED_TREAD{0.5, 0.26, 0.2};
TUNE(bool, QUAY_STAIRS, true);
TUNE(double, QUAY_STAIR_NEAR, 0.6); TUNE(double, QUAY_STAIR_STEP, 4);

struct Road { double half; std::vector<XZ> pts; };
struct Pt { double x, z; };

// stairs.ts:310 distance from a point to a polyline
inline double toLine(double x, double z, const std::vector<Pt>& pts) {
  double best = INFINITY;
  for (size_t i = 1; i < pts.size(); i++) {
    const Pt& a = pts[i - 1];
    const double dx = pts[i].x - a.x, dz = pts[i].z - a.z;
    const double l2 = (dx * dx + dz * dz) == 0 ? 1e-9 : dx * dx + dz * dz;
    const double t = jsMax(0, jsMin(1, ((x - a.x) * dx + (z - a.z) * dz) / l2));
    best = jsMin(best, jsHypot({a.x + dx * t - x, a.z + dz * t - z}));
  }
  return best;
}

struct RoadP { double half; std::vector<Pt> pts; };

// stairs.ts:333 keepOffRoads
inline void keepOffRoads(std::vector<Pt>& pts, const std::vector<RoadP>& roads, double half) {
  for (const RoadP& r : roads) {
    const double need = r.half + half + 0.15;
    struct Near { double best, qx, qz, nx, nz, side; };
    std::vector<Near> near;
    for (const Pt& p : pts) {
      double best = INFINITY, qx = 0, qz = 0, nx = 0, nz = 0, side = 0;
      for (size_t i = 1; i < r.pts.size(); i++) {
        const Pt &a = r.pts[i - 1], &b = r.pts[i];
        const double dx = b.x - a.x, dz = b.z - a.z, L = jsOr1(jsHypot({dx, dz}));
        const double t = jsMax(0, jsMin(1, ((p.x - a.x) * dx + (p.z - a.z) * dz) / (L * L)));
        const double d = jsHypot({a.x + dx * t - p.x, a.z + dz * t - p.z});
        if (d < best) { best = d; qx = a.x + dx * t; qz = a.z + dz * t; nx = -dz / L; nz = dx / L; side = jsSign((p.x - qx) * nx + (p.z - qz) * nz); }
      }
      near.push_back({best, qx, qz, nx, nz, side});
    }
    bool anyNear = false;
    for (const Near& q : near) if (q.best < need) anyNear = true;
    if (!anyNear) continue;
    double vote = 0;
    for (const Near& q : near) vote += q.side * jsMax(0.05, q.best - r.half);
    const double side = vote >= 0 ? 1 : -1;
    for (size_t k = 0; k < pts.size(); k++) {
      const Near& q = near[k];
      if (q.best >= need && q.side == side) continue;
      pts[k].x = q.qx + q.nx * side * need;
      pts[k].z = q.qz + q.nz * side * need;
    }
  }
}

TUNE(double, END_DROP, 0.5);   // m a stairway may end above the ground before it
struct Cut { std::vector<Pt> pts; std::vector<double> ys; };

// stairs.ts:361 kerbTrim
inline std::optional<Cut> kerbTrim(const std::vector<Pt>& pts, const std::vector<double>& ys, const std::vector<RoadP>& roads) {
  auto onRoad = [&](double x, double z) -> bool { for (const RoadP& r : roads) if (toLine(x, z, r.pts) < r.half + 0.3) return true; return false; };
  std::vector<double> cum{0};
  for (size_t i = 1; i < pts.size(); i++) cum.push_back(cum[i - 1] + jsHypot({pts[i].x - pts[i - 1].x, pts[i].z - pts[i - 1].z}));
  const double total = cum.back();
  struct Q { double x, z, y; };
  auto at = [&](double d) -> Q {
    size_t i = 1;
    while (i < pts.size() - 1 && cum[i] < d) i++;
    const double dd = cum[i] - cum[i - 1];
    const double t = jsMax(0, jsMin(1, (d - cum[i - 1]) / jsOr1(dd)));
    return {pts[i - 1].x + (pts[i].x - pts[i - 1].x) * t, pts[i - 1].z + (pts[i].z - pts[i - 1].z) * t, ys[i - 1] + (ys[i] - ys[i - 1]) * t};
  };
  double d0 = 0;
  while (d0 < total && onRoad(at(d0).x, at(d0).z)) d0 += 0.25;
  double d1 = total;
  while (d1 > d0 && onRoad(at(d1).x, at(d1).z)) d1 -= 0.25;
  if (d1 - d0 < 1) return std::nullopt;
  if (d0 == 0 && d1 == total) return Cut{pts, ys};
  const Q a = at(d0), b = at(d1);
  Cut out;
  out.pts.push_back({a.x, a.z}); out.ys.push_back(a.y);
  for (size_t i = 1; i + 1 < pts.size(); i++) if (cum[i] > d0 && cum[i] < d1) { out.pts.push_back(pts[i]); out.ys.push_back(ys[i]); }
  out.pts.push_back({b.x, b.z}); out.ys.push_back(b.y);
  return out;
}

struct Painted { double x, z, radius; };

struct StairsLayer {
  bool worn = false;   // (port: the game sets it, the comparison with the TypeScript does not) side walls of weathered concrete: along a slope they stand 2 m high and were the palest thing in the street

  Terrain* terrain;
  std::set<std::string> named;                       // the region's named stairways (SF: SF_STAIRWAYS, 'Lyon Street'): built whole as flights
  /** builds one named (`name`) or quay (name '') flight whole into `out`: line = x,z,y triples, `width` the way's own (stairs.ts:176 stairway(out, line, spec.width ?? max(1.6, e.width || 2.4), spec.style) + decorate) */
  std::function<void(MeshBuilder& out, const std::string& name, const std::vector<double>& line, double width)> special;
  std::vector<Painted> painted;
  std::vector<Painted> built;   // (port) places where a landmark's model draws its own steps: no public flight there (its handrails stood out of the porch of the Sacre-Coeur)
  std::function<bool(double, double)> drawnBy;       // City.inCover (empty on a fresh City)
  const std::vector<QuayWall>* quayWalls = nullptr;   // (port) the quay walls: where one with a parapet runs beside a stair, that is its guard
  mutable std::function<void(const std::vector<quaysteps::P3>&, double width, bool drawn)> quaySaid;   // (port) what became of each stair along the quay walls, for tests/quay_steps.cpp
  mutable int skippedSpecial = 0, builtSpecial = 0;  // named / quay flights drawn nowhere (no `special` hook) / built whole as flights and landings

  std::vector<TileMesh> build(const Near& near, const Rect& rect) const {
    const double concreteT = surfaceTag("concrete"), graniteT = surfaceTag("granite"), settsT = surfaceTag("setts"), ashlarT = surfaceTag("ashlar");
    struct Kept { double mx, mz, dx, dz; };
    std::vector<Kept> kept;
    struct Bore { double half; std::vector<XZ> pts; };
    std::vector<Bore> bores;
    for (const PackedEdge* r : near.edges) if (r->bore && !r->foot) bores.push_back({r->width / 2 + jsMax(r->walk, 0.6) + 1, unpackPoints(r->points)});
    auto inBore = [&](const XZ& q) -> bool {
      for (const Bore& b : bores) {
        for (size_t i = 1; i < b.pts.size(); i++) {
          const XZ &a = b.pts[i - 1], &c = b.pts[i];
          const double dx = c.x - a.x, dz = c.z - a.z, l2 = (dx * dx + dz * dz) == 0 ? 1e-9 : dx * dx + dz * dz;
          const double t = ((q.x - a.x) * dx + (q.z - a.z) * dz) / l2;
          if (t < -0.02 || t > 1.02) continue;
          if (jsHypot({a.x + dx * jsMax(0, jsMin(1, t)) - q.x, a.z + dz * jsMax(0, jsMin(1, t)) - q.z}) < b.half) return true;
        }
      }
      return false;
    };
    std::vector<const PackedEdge*> flights;
    for (const PackedEdge& e : near.tile->edges) {
      if (!(e.kind == "steps" && !e.tunnel && !((e.layer ? *e.layer : 0) < 0))) continue;
      if (!bores.empty()) { bool hit = false; for (const XZ& q : unpackPoints(e.points)) if (inBore(q)) { hit = true; break; } if (hit) continue; }
      const size_t ki = (size_t)std::floor((double)e.points.size() / 4) * 2;
      if (drawnBy && drawnBy(e.points[ki], e.points[ki + 1])) continue;
      const std::vector<XZ> p = unpackPoints(e.points);
      if (p.size() < 2) continue;
      const XZ &a = p.front(), &b = p.back();
      const double L = jsOr1(jsHypot({b.x - a.x, b.z - a.z}));
      const Kept f{(a.x + b.x) / 2, (a.z + b.z) / 2, (b.x - a.x) / L, (b.z - a.z) / L};
      bool dup = false;
      for (const Kept& k : kept) if (jsHypot({k.mx - f.mx, k.mz - f.mz}) < 4 && std::fabs(k.dx * f.dx + k.dz * f.dz) > 0.9) { dup = true; break; }
      if (dup) continue;
      kept.push_back(f);
      // (the rise filter, stairs.ts:129)
      double mx = -INFINITY, mn = INFINITY;
      for (size_t i = 0; i < p.size(); i++) { const double y = e.heights && i < e.heights->size() ? (*e.heights)[i] : terrain->heightAt(p[i].x, p[i].z); mx = jsMax(mx, y); mn = jsMin(mn, y); }
      if (!(mx - mn >= 0.8)) continue;
      flights.push_back(&e);
    }
    std::vector<TileMesh> res;
    if (flights.empty()) return res;
    MeshBuilder out, quayOut;
    auto inRect = [&](double x, double z) { return x >= rect.x0 && x < rect.x1 && z >= rect.z0 && z < rect.z1; };
    std::vector<RoadP> roads;
    for (const PackedEdge* r : near.edges)
      if (!r->foot && r->kind != "steps" && r->width > 0 && !r->tunnel && !r->bridge && !r->ramp && (!r->layer || *r->layer == 0)) {
        RoadP rp{r->width / 2, {}};
        for (const XZ& q : unpackPoints(r->points)) rp.pts.push_back({q.x, q.z});
        roads.push_back(std::move(rp));
      }
    for (const PackedEdge* ep : flights) {
      const PackedEdge& e = *ep;
      std::vector<Pt> raw;
      for (const XZ& q : unpackPoints(e.points)) raw.push_back({q.x, q.z});
      if (raw.size() < 2) continue;
      std::vector<double> heights;
      for (size_t i = 0; i < raw.size(); i++) heights.push_back(e.heights && i < e.heights->size() ? (*e.heights)[i] : terrain->heightAt(raw[i].x, raw[i].z));
      const bool isNamed = e.name && named.count(*e.name);
      std::optional<Cut> cut = isNamed ? std::optional<Cut>(Cut{raw, heights}) : kerbTrim(raw, heights, roads);
      if (!cut) continue;
      std::vector<Pt> pts = cut->pts;
      bool quay = false;
      if (!isNamed && QUAY_STAIRS && terrain->walls()) {
        size_t n = 0;
        for (const Pt& p : pts) if (terrain->walls()->signed_(p.x, p.z, QUAY_STAIR_STEP).has_value()) n++;
        quay = (double)n >= QUAY_STAIR_NEAR * (double)pts.size();
      }
      if (isNamed || quay) {  // stairs.ts:167
        const bool ours = !isNamed && worn && quaysteps::on();   // (port) quay_steps.hpp
        if (!special && !ours) { skippedSpecial++; continue; }
        const Pt& mid = pts[(size_t)std::floor((double)pts.size() / 2)];
        if (!inRect(mid.x, mid.z)) continue;
        if (ours) {
          std::vector<quaysteps::P3> q; for (size_t i = 0; i < pts.size(); i++) if (q.empty() || std::hypot(pts[i].x - q.back().x, pts[i].z - q.back().z) > .05) q.push_back({pts[i].x, pts[i].z, cut->ys[i]});
          if (q.size() < 2) continue; const double wide = jsMax(1.6, e.width == 0 ? 2.4 : e.width); const auto hAt = [&](double x, double z) { return terrain->heightAt(x, z); };
          const auto bridge = [&](double x, double z, double y) { for (const PackedEdge* r : near.edges) if (r->kind != "steps" && (r->bridge || (r->layer && *r->layer > 0)) && r->heights) { const auto w = unpackPoints(r->points); for (size_t i = 0; i + 1 < w.size() && i + 1 < r->heights->size(); i++) { const double dx = w[i + 1].x - w[i].x, dz = w[i + 1].z - w[i].z, l2 = jsMax(1e-6, dx * dx + dz * dz), t = jsMax(0, jsMin(1, ((x - w[i].x) * dx + (z - w[i].z) * dz) / l2)); if (std::hypot(w[i].x + dx * t - x, w[i].z + dz * t - z) < r->width / 2 + 2.5 && std::fabs((*r->heights)[i] + ((*r->heights)[i + 1] - (*r->heights)[i]) * t - y) < quaysteps::MEETS) return true; } } return false; };
          const bool ok = quaysteps::leads(hAt, bridge, q, wide / 2); if (quaySaid) quaySaid(q, wide, ok);
          if (ok) { std::vector<const QuayWall*> by; if (quayWalls) for (const QuayWall& w : *quayWalls) if (w.parapet ? *w.parapet > 0 : w.top - w.low >= 3.2) { const double r = std::hypot(w.bx - w.ax, w.bz - w.az) / 2 + 45; if (std::fabs((w.ax + w.bx) / 2 - q[0].x) < r && std::fabs((w.az + w.bz) / 2 - q[0].z) < r) by.push_back(&w); }
            // the quay's parapet runs along the flight's own middle (the mapped line lies on the wall): the flight goes down on the river's side of it, or half of it stood in the pavement behind a wall of its own
            double run = wide; { const double slim = jsMin(wide, quaysteps::SLIM); std::vector<double> mx(q.size(), 0), mz(q.size(), 0); size_t in = 0, last = q.size();
              for (size_t i = 0; i < q.size(); i++) { double best = wide / 2 + .3; bool hit = false; for (const QuayWall* w : by) { if (!w->parapet) continue; const double l = jsMax(.05, std::hypot(w->bx - w->ax, w->bz - w->az)), ux = (w->bx - w->ax) / l, uz = (w->bz - w->az) / l, t = (q[i].x - w->ax) * ux + (q[i].z - w->az) * uz, d = (q[i].x - w->ax) * uz - (q[i].z - w->az) * ux; if (t < -.3 || t > l + .3 || std::fabs(d) >= best) continue; const size_t j = i ? i - 1 : 0; const double ex = q[j + 1].x - q[j].x, ez = q[j + 1].z - q[j].z; if (std::fabs(ex * ux + ez * uz) < .8 * std::hypot(ex, ez)) continue; best = std::fabs(d); hit = true; const double by_ = -(d + .46 + slim / 2); mx[i] = uz * by_; mz[i] = -ux * by_; }
                if (!hit) continue; if (last == q.size()) for (size_t j = 0; j < i; j++) { mx[j] = mx[i]; mz[j] = mz[i]; } last = i; in++; }
              if (in * 2 >= q.size()) { run = slim; for (size_t i = 0; i < q.size(); i++) { if (i && mx[i] == 0 && mz[i] == 0) { mx[i] = mx[i - 1]; mz[i] = mz[i - 1]; } q[i].x += mx[i]; q[i].z += mz[i]; } } }
            quaysteps::build(quayOut, q, run, hAt, [&](double x, double z, double pave) { for (const QuayWall* w : by) { const double l = jsMax(.05, std::hypot(w->bx - w->ax, w->bz - w->az)), ux = (w->bx - w->ax) / l, uz = (w->bz - w->az) / l, t = (x - w->ax) * ux + (z - w->az) * uz; if (t > -.1 && t < l + .1 && std::fabs((x - w->ax) * uz - (z - w->az) * ux) < quaysteps::WALL_NEAR && w->top > pave - .5) return true; } return false; },
              [&](double x, double z, double pave, quaysteps::P3& to) { double best = quaysteps::JOIN; bool got = false; for (const QuayWall* w : by) { if (!w->parapet || std::fabs(w->top - pave) > 1) continue; const double l = jsMax(.05, std::hypot(w->bx - w->ax, w->bz - w->az)), ux = (w->bx - w->ax) / l, uz = (w->bz - w->az) / l, t = jsMax(0, jsMin(l, (x - w->ax) * ux + (z - w->az) * uz)), px = w->ax + ux * t - uz * .18, pz = w->az + uz * t + ux * .18, d = std::hypot(px - x, pz - z); if (d < best) { best = d; got = true; to = {px, pz, pave + quaysteps::GUARD}; } } return got; }); builtSpecial++; }
          continue;
        }
        std::vector<double> line;
        for (size_t i = 0; i < pts.size(); i++) { line.push_back(pts[i].x); line.push_back(pts[i].z); line.push_back(cut->ys[i]); }
        special(out, isNamed ? *e.name : std::string(), line, e.width == 0 ? 2.4 : e.width);
        builtSpecial++;
        continue;
      }
      const double half = jsMax(0.8, jsMin(3, (e.width == 0 ? 2.4 : e.width) / 2));
      keepOffRoads(pts, roads, half);
      const double pitch = STONE_STEPS && e.stepPitch && *e.stepPitch != 0 ? jsMax(PITCH_MIN, jsMin(PITCH_MAX, *e.stepPitch)) : TREAD;
      const bool stone = STONE_STEPS && (e.stoneSteps || e.surface == "cobblestone");
      const bool cobbled = e.surface == "cobblestone" || (STONE_STEPS && e.stepPitch && *e.stepPitch != 0 && *e.stepPitch >= PAS_DANE_MIN);
      const Rgb treadRgb = !stone && !cobbled ? CONCRETE : cobbled ? SETTS_TREAD : STONE_TREAD;
      const double treadTag = !stone && !cobbled ? concreteT : cobbled ? settsT : graniteT;
      const Rgb noseRgb = stone || cobbled ? STONE_NOSE : NOSING;
      const double noseTag = stone || cobbled ? graniteT : concreteT;
      const Rgb cheekRgb = stone ? ASHLAR_CHEEK : worn ? Rgb{0.44, 0.425, 0.39} : CONCRETE, copeRgb = stone ? ASHLAR_COPE : worn ? Rgb{0.50, 0.485, 0.45} : NOSING;
      const double cheekTag = stone ? ashlarT : concreteT;
      const double ramp = STONE_STEPS && e.sideRamp ? jsMin(RAMP_MAX, half * RAMP_SHARE) : 0;
      const double th = half - ramp;
      struct At { double x, z, dx, dz; };
      std::vector<At> at;
      for (size_t i = 1; i < pts.size(); i++) {
        const Pt &a = pts[i - 1], &b = pts[i];
        const double L = jsHypot({b.x - a.x, b.z - a.z});
        if (L < 0.05) continue;
        const double n = jsMax(1, jsRound(L / pitch));
        for (double k = 0; k < n; k++) at.push_back({a.x + ((b.x - a.x) * k) / n, a.z + ((b.z - a.z) * k) / n, (b.x - a.x) / L, (b.z - a.z) / L});
      }
      const Pt last = pts.back();
      at.push_back({last.x, last.z, at.empty() ? 1 : at.back().dx, at.empty() ? 0 : at.back().dz});
      if (at.size() < 2) continue;
      const bool park = e.park;
      const At mid0 = at[(size_t)std::floor((double)at.size() / 2)];
      if (std::any_of(built.begin(), built.end(), [&](const Painted& r) { return std::hypot(mid0.x - r.x, mid0.z - r.z) < r.radius; })) continue;
      bool rainbow = false;
      for (const Painted& r : painted) if (jsHypot({mid0.x - r.x, mid0.z - r.z}) < r.radius) { rainbow = true; break; }
      size_t riserNo = 0;
      std::vector<double> g0;
      for (const At& p : at) g0.push_back(park ? terrain->rawHeightAt(p.x, p.z) : terrain->heightAt(p.x, p.z));
      auto edge = [&](double s) { std::vector<double> v; for (const At& p : at) v.push_back(park ? terrain->rawHeightAt(p.x - p.dz * s * half, p.z + p.dx * s * half) : terrain->heightAt(p.x - p.dz * s * half, p.z + p.dx * s * half)); return v; };
      const std::vector<double> gL = edge(-1), gR = edge(1);
      std::vector<double> g;
      for (size_t i = 0; i < g0.size(); i++) g.push_back(park ? g0[i] : g0[i] + jsMin(CROSS_LIFT_MAX, jsMax(jsMax(0, gL[i] - g0[i]), gR[i] - g0[i])));
      auto gSide = [&](double s, size_t i) { return jsMin(g0[i], s < 0 ? gL[i] : gR[i]); };
      const double base = jsMin(g.front(), g.back());
      const double riser = pitch == TREAD ? RISER : jsMax(RISER_MIN, jsMin(RISER_MAX, std::fabs(g.back() - g.front()) / jsMax(1, (double)at.size() - 1)));
      std::vector<double> y;
      for (double h : g) y.push_back(base + jsRound((h - base) / riser) * riser + 0.15);
      if (worn && !park) for (int end : {0, 1}) {   // PORT-ONLY: a flight held up by the slope beside it (CROSS_LIFT_MAX) comes down to the street in steps, not cut off in the air
        const size_t N = at.size(), e0 = end ? N - 1 : 0; const double sg = end ? 0.8 : -0.8, foot = terrain->heightAt(at[e0].x + at[e0].dx * sg, at[e0].z + at[e0].dz * sg);
        if (y[e0] - foot < END_DROP) continue;
        if (static const bool sl = std::getenv("GP_STAIRLOG") != nullptr; sl) std::printf("stairend %.1f %.1f drop %.2f own ground %.2f under %.2f steps %zu\n", at[e0].x, at[e0].z, y[e0] - foot, g0[e0], foot, N);
        for (size_t k = 0; k < N; k++) { const size_t i = end ? N - 1 - k : k; const double cap = jsMax(foot + 0.15 + (double)k * RISER, g0[i] + 0.15); if (y[i] <= cap) break; y[i] = cap; }
      }
      const std::array<V2, 4> UV = {V2{0, 0}, V2{1, 0}, V2{1, 1}, V2{0, 1}};
      for (size_t i = 0; i + 1 < at.size(); i++) {
        const At& p = at[i]; const At& q = at[i + 1];
        if (!inRect((p.x + q.x) / 2, (p.z + q.z) / 2)) continue;
        const double nx = -p.dz, nz = p.dx;
        const double top = jsMax(y[i], y[i + 1]);
        const double ya = y[i];
        auto P = [&](const At& r, double o, double h) -> V3 { return {r.x + nx * o, h, r.z + nz * o}; };
        if (park) {
          const double ga = g[i] + 0.06, gb = g[i + 1] + 0.06;
          out.quad({P(p, -half, ga), P(p, half, ga), P(q, half, gb), P(q, -half, gb)}, {0, 1, 0}, UV, TRAIL_EARTH, 0);
          out.quad({P(p, -half, ga), P(p, half, ga), P(p, half, ga + 0.14), P(p, -half, ga + 0.14)}, {-p.dx, 0, -p.dz}, UV, TRAIL_TIMBER, 0);
          out.quad({P(p, -half, ga + 0.14), P(p, half, ga + 0.14), P(p, half, ga + 0.14), P(p, -half, ga + 0.14)}, {0, 1, 0}, UV, TRAIL_TIMBER, 0);
          continue;
        }
        out.quad({P(p, -th, ya), P(p, th, ya), P(q, th, ya), P(q, -th, ya)}, {0, 1, 0}, UV, rainbow ? PAINTED_TREAD : treadRgb, treadTag);
        if (ramp > 0) for (double s : {-1.0, 1.0}) {
          const double ra = g[i] + 0.15, rb = g[i + 1] + 0.15, o0 = s * th, o1 = s * half;
          out.quad({P(p, o0, ra), P(p, o1, ra), P(q, o1, rb), P(q, o0, rb)}, {0, 1, 0}, UV, SETTS_TREAD, settsT);
        }
        if (std::fabs(y[i + 1] - ya) > 0.01) {
          const double lo = jsMin(ya, y[i + 1]);
          const double hi = jsMax(ya, y[i + 1]);
          const double f = y[i + 1] > ya ? -1 : 1;
          out.quad({P(q, -th, lo), P(q, th, lo), P(q, th, hi), P(q, -th, hi)}, {p.dx * f, 0, p.dz * f}, UV, rainbow ? RAINBOW[riserNo++ % 8] : noseRgb, rainbow ? 0 : noseTag);
        }
        for (double s : {-1.0, 1.0}) {
          const double o = s * (half + 0.15);
          const double gl = jsMin(gSide(s, i), gSide(s, i + 1)) - 0.3;
          auto out0 = [&](const At& r) { return terrain->heightAt(r.x + nx * (o + s * CHEEK_PROBE), r.z + nz * (o + s * CHEEK_PROBE)); };
          const double tp = stone ? jsMax(ya + 0.35, jsMin(ya + CHEEK_RETAIN_MAX, out0(p) + 0.12)) : ya + 0.35;
          const double tq = stone ? jsMax(top + 0.35, jsMin(top + CHEEK_RETAIN_MAX, out0(q) + 0.12)) : top + 0.35;
          const V3 wn{nx * s, 0, nz * s};
          out.quad({P(p, o, gl), P(q, o, gl), P(q, o, tq), P(p, o, tp)}, wn, UV, cheekRgb, cheekTag);
          out.quad({P(q, o - 0.3 * s, gl), P(p, o - 0.3 * s, gl), P(p, o - 0.3 * s, tp), P(q, o - 0.3 * s, tq)}, {-wn[0], 0, -wn[2]}, UV, cheekRgb, cheekTag);
          out.quad({P(p, o - 0.3 * s, tp), P(p, o, tp), P(q, o, tq), P(q, o - 0.3 * s, tq)}, {0, 1, 0}, UV, copeRgb, cheekTag);
        }
      }
      if (!park) for (double s : {-1.0, 1.0}) {
        const double o = s * (half - 0.1);
        for (size_t i = 0; i + 1 < at.size(); i += 6) {
          const size_t j = std::min(at.size() - 1, i + 6);
          const At& p = at[i]; const At& q = at[j];
          if (!inRect(p.x, p.z)) continue;
          auto P = [&](const At& r, double h) -> V3 { return {r.x - r.dz * o, h, r.z + r.dx * o}; };
          strut(out, P(p, y[i] + 0.9), P(q, y[j] + 0.9), 0.03, 0.03, RAIL, 0, false);
          strut(out, P(p, y[i]), P(p, y[i] + 0.9), 0.025, 0.025, RAIL, 0, false);
        }
      }
    }
    if (!quayOut.indices.empty()) res.push_back({"stairs:quay:" + near.key, 3, "cartoonQuay", std::move(quayOut)});
    if (out.indices.empty()) return res;
    res.push_back({"stairs:" + near.key, 3, "cartoonLandmark", std::move(out)});
    return res;
  }
};

}  // namespace stairs
}  // namespace geo
