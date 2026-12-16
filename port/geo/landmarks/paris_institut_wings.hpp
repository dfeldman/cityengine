// landmarks/paris/palaces/institut-wings.ts — the Institut de France's wings and ranges (the chapel and dome are institutDome).
// Line-by-line; `// institut-wings.ts:N`.
#pragma once
#include "paris_palaces_common.hpp"
#include "paris_palaces_wall.hpp"

namespace geo {
namespace institut_wings_ts {
using namespace palaces;

constexpr double HX = 87.2;   // institut-wings.ts:8 the design footprint: OSM relation 967665's box turned 18.5 deg to the Institut's axes
constexpr double HZ = 85.6;
constexpr double DOME_X = 21.7, DOME_Z = -45.9;   // :11 the dome's centre in this frame

// :14 OSM's outline and its two courts in this frame (relation 967665, osmium 2026-11-04), simplified to 0.6 m
inline const std::vector<Ring> PLAN = {
  pts({87.2, -64.3, 86.6, -64.3, 61.8, -64.2, 60.5, -61.2, 54.6, -46.6, 52.5, -41.6, 48.7, -32.3, 47.6, -29.6, 28.0, -29.6, 28.0, -28.3, 26.3, -28.3, 26.4, -27.6, 20.9, -27.6, 7.1, -27.7, 6.4, -26.7, 3.6, -22.5, -4.0, -11.1, -19.2, 11.7, -32.5, 31.7, -48.0, 55.1, -61.0, 74.5, -62.5, 76.7, -68.4, 85.6, -87.2, 72.9, -83.5, 67.2, -71.9, 75.2, -69.7, 71.9, -54.5, 49.2, -56.9, 47.7, -56.3, 46.8, -53.3, 42.6, -50.7, 38.6, -49.6, 39.4, -20.5, -4.2, -21.7, -5.0, -21.1, -5.9, -17.9, -10.4, -15.7, -13.8, -27.3, -21.3, -34.6, -26.1, -36.7, -27.7, -38.9, -24.4, -42.5, -18.9, -43.3, -18.7, -50.8, -7.4, -48.9, -6.2, -49.4, -5.4, -51.7, -2.3, -55.3, 3.5, -59.8, 10.2, -62.4, 14.0, -64.3, 12.7, -66.6, 15.9, -67.1, 17.0, -69.2, 19.9, -69.7, 20.9, -72.0, 24.4, -72.0, 25.5, -74.2, 28.7, -77.3, 33.6, -83.2, 29.5, -74.4, 15.4, -53.5, -17.2, -54.5, -18.8, -49.3, -31.2, -47.4, -35.5, -43.0, -32.7, -40.7, -36.3, -42.0, -36.1, -42.3, -37.7, -42.5, -60.8, -42.8, -84.2, -42.8, -84.8, -41.3, -84.8, -24.8, -84.9, -22.6, -85.0, -22.6, -83.3, -22.7, -68.6, -11.8, -68.8, -11.4, -67.9, -10.4, -65.8, -9.2, -63.8, -7.9, -61.9, -6.3, -60.2, -4.8, -58.6, -3.2, -57.3, -0.9, -55.8, 1.3, -54.6, 3.6, -53.6, 6.0, -52.8, 8.4, -52.2, 8.4, -53.2, 13.5, -53.2, 13.5, -58.4, 15.4, -58.4, 15.4, -60.3, 20.4, -60.3, 20.5, -58.5, 22.3, -58.5, 24.1, -58.5, 24.0, -60.3, 29.0, -60.3, 29.0, -58.4, 31.0, -58.4, 32.1, -54.4, 31.0, -53.3, 36.1, -53.3, 36.1, -52.3, 36.8, -52.4, 39.1, -53.0, 41.3, -53.8, 43.4, -54.8, 45.5, -55.9, 46.4, -56.5, 48.3, -57.9, 50.0, -59.4, 50.7, -60.2, 51.6, -61.1, 53.1, -63.0, 54.0, -64.3, 54.4, -64.9, 55.5, -67.0, 56.4, -69.1, 67.3, -69.2, 67.3, -80.0, 67.2, -84.5, 67.2, -85.4, 87.1, -85.6}),
  pts({45.0, -42.8, 43.7, -46.2, 35.9, -46.0, 36.0, -35.3, 42.1, -35.3}),
  pts({8.3, -38.9, 8.3, -42.9, 8.3, -46.1, 4.9, -48.5, 2.8, -45.5, -6.7, -52.0, -14.2, -57.0, -12.4, -59.8, -16.0, -62.3, -22.2, -59.4, -31.8, -44.6, -32.2, -36.8, -28.9, -34.7, -27.1, -37.5, -19.6, -32.4, -10.1, -26.1, -11.9, -23.4, -8.2, -20.9, -1.9, -23.7, -0.3, -26.1, 3.3, -31.4, 6.7, -36.5}),
};

// ---- tunables: heights (m) and the quai front's rhythm
constexpr double EAVES = 12.2;     // :23 the wings' cornice; the back ranges share it under their mansards
constexpr double RISE = 3.6;       // the mansard over the whole plan
constexpr double COURSE = 5.0;     // the string course between the rusticated ground floor and the piano nobile
constexpr double BAY = 3.9;        // the window rhythm along the two curved wings
constexpr double PAV_EAVES = 15.6; // the end pavilions, a storey higher than the wings
constexpr double PAV_ROOF = 7.5;   // and their steep square slate roofs
// :30 the end pavilions on the quai (x0, x1, z0, z1)
inline constexpr double PAVILIONS[2][4] = {{67.3, 87.2, -85.6, -64.3}, {-42.8, -22.6, -85.0, -68.6}};
// :37 The Passage de l'Institut (OSM way 920086123) through the west wing
inline const std::vector<Opening> PASSAGES = {{{60.5, -61.2}, {54.0, -64.3}, 1.5, 4.2}};
constexpr double CHAPEL[2] = {8.0, 31.5};   // :39 the chapel's front between the wings, which `institutDome` dresses

// :69 The quai fronts of the curved wings: every outline edge ahead of the dome that faces the river, outside the chapel and pavilions.
inline std::vector<std::vector<P2>> frontRuns() {
  const Ring& ring = PLAN[0];
  std::vector<std::vector<P2>> runs;
  std::vector<P2> cur;
  auto inPav = [&](const P2& m) -> bool {
    for (const auto& pv : PAVILIONS) if (m.x > pv[0] - 0.5 && m.x < pv[1] + 0.5 && m.z > pv[2] - 0.5 && m.z < pv[3] + 0.5) return true;
    return false;
  };
  for (size_t i = 0; i < ring.size(); i++) {
    const P2 a = ring[i];
    const P2 b = ring[(i + 1) % ring.size()];
    const P2 m{(a.x + b.x) / 2, (a.z + b.z) / 2};
    const double L = jsHypot({b.x - a.x, b.z - a.z});
    // facing the quai: the edge's normal (either side) mostly along z, the wall ahead of the dome
    const bool facing = std::fabs(b.x - a.x) / L > 0.35;
    const bool ok = facing && L > 0.8 && m.z < DOME_Z - 2 && m.z > -72 && !(m.x > CHAPEL[0] && m.x < CHAPEL[1]) && !inPav(m);
    if (ok) {
      if (cur.empty()) cur.push_back(a);
      cur.push_back(b);
    } else if (!cur.empty()) { runs.push_back(cur); cur.clear(); }
  }
  if (!cur.empty()) runs.push_back(cur);
  std::vector<std::vector<P2>> out;
  for (auto& r : runs) if (r.size() > 2) out.push_back(r);
  return out;
}

// :91
inline void hemicycle(MeshBuilder& out, const Pal& p) {
  const Rgb rust = shade(p.stone, 0.8);
  const Rgb voidc{0.2, 0.21, 0.23};
  for (const auto& run : frontRuns()) {
    // walls whose outward normal faces -z (the quai)
    std::vector<Wall> walls;
    std::vector<std::array<P2, 2>> ends;
    for (size_t i = 0; i + 1 < run.size(); i++) {
      P2 a = run[i];
      P2 b = run[i + 1];
      const Wall w0 = wallOn(out, a, b);
      const P2 o = w0.at(0, 1);
      bool swapped = false;
      if (o.z > a.z) { const P2 t = a; a = b; b = t; swapped = true; }
      walls.push_back(!swapped ? w0 : wallOn(out, a, b));
      ends.push_back({a, b});
    }
    // where a passage comes through (its arch and surround are the extrusion's): no rustication or bay arch over it
    struct Gap { double g0, g1, top; };
    std::vector<std::vector<Gap>> gaps;
    for (const auto& e : ends) {
      std::vector<Gap> g;
      for (const Span& s : openingSpans(e[0], e[1], PASSAGES)) g.push_back({s.u0 - OPENING.band, s.u1 + OPENING.band, s.top + OPENING.clear});
      gaps.push_back(g);
    }
    auto rects = [&](size_t k, double u0, double u1, double y, const std::function<void(double, double)>& draw) {
      double u = u0;
      for (const Gap& g : gaps[k]) if (y < g.top && g.g1 > u && g.g0 < u1) { if (g.g0 > u) draw(u, g.g0); u = std::max(u, g.g1); }
      if (u1 > u) draw(u, u1);
    };
    // the wall-wide courses: rustication, string course, cornice, balustrade
    for (size_t k = 0; k < walls.size(); k++) {
      const Wall& w = walls[k];
      for (double y = 0.6; y < COURSE; y += 0.62) rects(k, 0, w.L, y + 0.07, [&](double u0, double u1) { w.rect(u0, u1, y, y + 0.07, rust, 0.05); });
      w.slab(0, w.L, COURSE, COURSE + 0.35, 0.22, p.trim, 0);
      w.slab(0, w.L, EAVES - 0.7, EAVES, 0.5, p.trim, 0);
      w.slab(0, w.L, EAVES, EAVES + 0.18, 0.12, p.trim, 0);
      w.slab(0, w.L, EAVES + 0.95, EAVES + 1.12, 0.14, p.trim, 0);
    }
    // the bays, laid along the run's length so the rhythm carries across OSM's short edges
    std::vector<double> lens;
    for (const Wall& w : walls) lens.push_back(w.L);
    double total = 0;
    for (double l : lens) total += l;
    const double n = std::max(1.0, jsRound(total / BAY));
    const double step = total / n;
    auto find = [&](double s) -> std::pair<size_t, double> {
      size_t k = 0;
      while (k < walls.size() - 1 && s > lens[k]) { s -= lens[k]; k++; }
      return {k, std::min(std::max(s, 0.0), lens[k])};
    };
    // a run is drawn from whichever end; walls were flipped to face the quai, so place by the wall's own `u` near s
    for (int j = 0; j <= n; j++) {
      // the pilasters at the bay joints, up the piano nobile to the cornice
      const auto wu = find(j * step);
      const Wall& w = walls[wu.first];
      const double u = wu.second;
      w.slab(u - 0.36, u + 0.36, COURSE + 0.35, EAVES - 0.7, 0.26, p.stone, 0);
      w.slab(u - 0.44, u + 0.44, EAVES - 1.15, EAVES - 0.7, 0.32, p.trim, 0);
      // balusters over the joints and between
      if (j < n) {
        for (int b = 0; b < 6; b++) {
          const auto wbu = find(j * step + (b + 0.5) * (step / 6));
          walls[wbu.first].slab(wbu.second - 0.11, wbu.second + 0.11, EAVES + 0.18, EAVES + 0.95, 0.1, p.stone, 0);
        }
      }
    }
    for (int j = 0; j < n; j++) {
      const auto wu = find((j + 0.5) * step);
      const size_t k = wu.first;
      const Wall& w = walls[k];
      const double u = wu.second;
      // the ground floor's round-headed openings in the rustication (not over a passage's own arch)
      bool hit = false;
      for (const Gap& g : gaps[k]) if (u + 0.85 > g.g0 && u - 0.85 < g.g1) { hit = true; break; }
      if (!hit) w.arch(u, 0.4, 1.7, 3.9, voidc, 0.08);
      // the piano nobile: a tall window, its frame and its cornice
      w.rect(u - 0.92, u + 0.92, COURSE + 0.95, COURSE + 4.65, p.trim, 0.08);
      w.rect(u - 0.72, u + 0.72, COURSE + 1.1, COURSE + 4.45, p.glass, 0.11);
      w.slab(u - 1.05, u + 1.05, COURSE + 4.75, COURSE + 5.0, 0.24, p.trim, 0);
      // the attic's small window under the cornice
      w.rect(u - 0.5, u + 0.5, EAVES - 2.3, EAVES - 1.35, p.glass, 0.1);
    }
  }
}

// :151 An end pavilion: three storeys, quoined, giant pilasters to the quai, a steep square slate roof.
inline void pavilion(MeshBuilder& out, const Pal& p, double x0, double x1, double z0, double z1) {
  {
    RangeOpts o; o.eaves = PAV_EAVES; o.bay = 3.3; o.win = 1.5; o.rustic = 0.62; o.rusticTo = COURSE; o.courses = true; o.quoins = true; o.cornice = 0.6;
    o.storeys = {{0, 3.0, true, 0.9}, {COURSE, 3.6, false, 1.0}, {10.2, 2.8, false, 0.8}};
    range(out, x0 - 0.3, x1 + 0.3, z0 - 0.3, z1 + 0.3, p, o);
  }
  const double w = x1 - x0;
  for (double f : {0.08, 0.32, 0.68, 0.92}) {
    const double t = x0 + w * f;
    slabOn(out, Face::mz, z0 - 0.3, t - 0.42, t + 0.42, COURSE + 0.35, PAV_EAVES - 0.6, 0.28, p.stone);
  }
  PavOpts po; po.top = std::min(w, z1 - z0) * 0.25;
  pavilionRoof(out, x0 - 0.3, x1 + 0.3, z0 - 0.3, z1 + 0.3, PAV_EAVES, PAV_ROOF, p, po);
}

// :60
inline void draw(MeshBuilder& out) {
  const Pal p = palette("#e2d8c3", "#4b5359");
  {
    ExtrudeOpts o; o.eaves = EAVES; o.rise = RISE; o.bay = 3.6; o.win = 1.4;
    o.storeys = {{0, 3.0, false, 1.0}, {COURSE, 3.4, false, 1.0}, {9.0, 1.6, false, 0.4}};
    o.openings = PASSAGES;
    extrude(out, PLAN, p, o);
  }
  for (const Opening& op : PASSAGES) passageVault(out, op, p);
  hemicycle(out, p);
  for (const auto& pv : PAVILIONS) pavilion(out, p, pv[0], pv[1], pv[2], pv[3]);
}

}  // namespace institut_wings_ts

// institut-wings.ts:56
inline void institutWings(MeshBuilder& out, const Fit& fit) {
  palaces::fitted(out, fit, institut_wings_ts::HX, institut_wings_ts::HZ, [](MeshBuilder& q) { institut_wings_ts::draw(q); });
}

}  // namespace geo
