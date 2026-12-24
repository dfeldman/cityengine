// landmarks/sf/ring-tower.ts — downtown towers as a family: the shared ringTower() builder (a tower raised from its fitted
// footprint, dressed by a preset) and its four presets. Line-by-line; `// ring-tower.ts:N` tags.
#pragma once
#include <cmath>
#include <optional>
#include <string>
#include <vector>
#include "kit.hpp"
#include "tower.hpp"
#include "sf_moscone_west.hpp"
#include "../js_trig.hpp"
#include "../jsnum.hpp"

namespace geo {
namespace sf_ring_tower_ts {  // file-local TS names (ring-tower.ts)

// :22 TowerPreset
struct Setback { double frac; double drawn; };  // [fraction of the height, metres drawn in]
struct TowerBase { double height; Rgb colour; };
struct TowerPreset {
  double height = 0;                      // :23
  Rgb wall{0, 0, 0};                      // :24
  Rgb glass{0, 0, 0};                     // :25
  std::string pattern;                    // :26 'vertical' | 'horizontal' | 'grid'
  double pitch = 0;                       // :28 metres between fins / floors
  double solid = 0;                       // :30 the pattern's wall share, 0..1
  std::optional<std::vector<Setback>> setbacks;  // :32
  std::string crown;                      // :33 'flat' | 'stepped' | 'mast' | 'lantern' | '' (none)
  std::optional<TowerBase> base;          // :35 a base of a different colour up to this height
};

// :39 inset(ring, d) — the footprint drawn in by d metres toward its centroid.
inline Ring inset(const Ring& ring, double d) {
  double cx = 0;
  double cz = 0;
  for (const P2& p : ring) { cx += p.x; cz += p.z; }
  cx /= (double)ring.size();
  cz /= (double)ring.size();
  Ring out;
  for (const P2& p : ring) {
    const double dx = p.x - cx;
    const double dz = p.z - cz;
    const double l = jsOr1(jsHypot({dx, dz}));
    const double k = jsMax(0.2, (l - d) / l);
    out.push_back(P2{cx + dx * k, cz + dz * k});
  }
  return out;
}

// :55 band(out, ring, y0, y1, p) — one band of wall on the ring, the pattern applied to each edge.
inline void band(MeshBuilder& out, const Ring& ring, double y0, double y1, const TowerPreset& p) {
  for (size_t i = 0; i < ring.size(); i++) {
    const P2 a = ring[i];
    const P2 b = ring[(i + 1) % ring.size()];
    const double L = jsHypot({b.x - a.x, b.z - a.z});
    if (L < 0.2) continue;
    const double nx = (b.z - a.z) / L;
    const double nz = -(b.x - a.x) / L;
    auto quad = [&](double u0, double u1, double ya, double yb, const Rgb& c, double out_) {
      auto P = [&](double u, double y) -> V3 { return V3{a.x + (b.x - a.x) * u + nx * out_, y, a.z + (b.z - a.z) * u + nz * out_}; };
      out.quad({P(u0, ya), P(u1, ya), P(u1, yb), P(u0, yb)}, V3{nx, 0, nz}, {V2{0, 0}, V2{1, 0}, V2{1, 1}, V2{0, 1}}, c, 0);
    };
    if (TOWER_SHEETS && p.pattern == "grid") {   // (port) glass in a fine grid: one sheet, its frames in the shader
      const V2 k = glassCode(p.wall, false); const double nb = jsMax(1, jsRound(L / (p.pitch > 6 ? 3 : 1.5))), nf = jsMax(1, jsRound((y1 - y0) / p.pitch)); auto P = [&](double u, double y) -> V3 { return V3{a.x + (b.x - a.x) * u, y, a.z + (b.z - a.z) * u}; };
      out.quad({P(0, y0), P(1, y0), P(1, y1), P(0, y1)}, V3{nx, 0, nz}, {V2{k[0], k[1]}, V2{k[0] + nb, k[1]}, V2{k[0] + nb, k[1] + nf}, V2{k[0], k[1] + nf}}, p.glass, surfaceTag("glass")); continue;
    }
    if (p.pattern == "vertical") {  // :67
      const double n = jsMax(1, jsRound(L / p.pitch));
      for (int k = 0; k < (int)n; k++) {
        const double u0 = k / n;
        const double u1 = (k + 1) / n;
        const double us = u0 + (u1 - u0) * p.solid;
        quad(u0, us, y0, y1, p.wall, 0.25);                 // the fin, proud of the glass
        quad(us, u1, y0, y1, p.glass, 0);
        // and the fin's two cheeks, so it has depth seen along the face
        const double tx = (b.x - a.x) / L;
        const double tz = (b.z - a.z) / L;
        for (const auto& [u, sgn] : std::vector<std::pair<double, double>>{{u0, -1}, {us, 1}}) {
          const double x = a.x + (b.x - a.x) * u;
          const double z = a.z + (b.z - a.z) * u;
          out.quad({V3{x, y0, z}, V3{x + nx * 0.25, y0, z + nz * 0.25}, V3{x + nx * 0.25, y1, z + nz * 0.25}, V3{x, y1, z}},
                   V3{tx * sgn, 0, tz * sgn}, {V2{0, 0}, V2{1, 0}, V2{1, 1}, V2{0, 1}}, p.wall, 0);
        }
      }
    } else {  // :93 horizontal bands (and a grid adds mullions)
      const double floors = jsMax(1, jsRound((y1 - y0) / p.pitch));
      for (int f = 0; f < (int)floors; f++) {
        const double ya = y0 + ((y1 - y0) * f) / floors;
        const double yb = y0 + ((y1 - y0) * (f + 1)) / floors;
        const double ys = ya + (yb - ya) * p.solid;
        quad(0, 1, ya, ys, p.wall, 0.15);
        if (p.pattern == "grid") {
          const double n = jsMax(1, jsRound(L / 3));
          for (int k = 0; k < (int)n; k++) {
            quad(k / n, k / n + 0.12 / n * 3, ys, yb, p.wall, 0.1);
            quad(k / n + 0.12 / n * 3, (k + 1) / n, ys, yb, p.glass, 0);
          }
        } else {
          quad(0, 1, ys, yb, p.glass, 0);
        }
      }
    }
  }
}

// :110 cap(out, ring, y, c) — the roof of a ring at height y, triangulated (earcut).
inline void cap(MeshBuilder& out, const Ring& ring, double y, const Rgb& c) {
  capPolygonWithHoles(out, {ring}, y, c, 0);
}

// :114 ringTower(out, fit, p)
inline void ringTower(MeshBuilder& out, const Fit& fit, const TowerPreset& p) {
  Ring given = (fit.ring && fit.ring->size() >= 3)
    ? *fit.ring
    : Ring{P2{-fit.hx, -fit.hz}, P2{fit.hx, -fit.hz}, P2{fit.hx, fit.hz}, P2{-fit.hx, fit.hz}};
  // counter-clockwise in (x, z), so each edge's (dz, -dx) is its outward normal whatever order the ring came in
  double area = 0;
  for (size_t i = 0; i < given.size(); i++) {
    const P2 a = given[i];
    const P2 b = given[(i + 1) % given.size()];
    area += a.x * b.z - b.x * a.z;
  }
  Ring ring = area >= 0 ? given : Ring(given.rbegin(), given.rend());
  // the building's own height from the manifest (OSM's), the preset's where there is none
  const double H = fit.height >= 40 ? fit.height : p.height;
  std::vector<double> cuts{0};
  if (p.setbacks) for (const Setback& s : *p.setbacks) cuts.push_back(s.frac * H);
  cuts.push_back(H);
  Ring r = ring;
  double drawn = 0;
  const double base = p.base ? p.base->height : 0;
  if (p.base) {  // :128
    TowerPreset bp = p;
    bp.wall = p.base->colour;
    bp.glass = p.base->colour;
    bp.pattern = "horizontal";
    bp.pitch = base;
    bp.solid = 0.3;
    band(out, r, 0, base, bp);
  }
  for (size_t i = 0; i + 1 < cuts.size(); i++) {  // :131
    const double y0 = jsMax(cuts[i], base);
    const double y1 = cuts[i + 1];
    if (i > 0) {
      drawn += (*p.setbacks)[i - 1].drawn;
      const Ring next = inset(ring, drawn);
      cap(out, r, cuts[i], p.wall);           // the ledge left by the setback
      r = next;
    }
    if (y1 > y0) band(out, r, y0, y1, p);
  }
  cap(out, r, H, p.wall);  // :142
  // the crown
  double cx = 0;
  double cz = 0;
  for (const P2& q : r) { cx += q.x; cz += q.z; }
  cx /= (double)r.size();
  cz /= (double)r.size();
  if (p.crown == "stepped") {  // :149
    const Ring r2 = inset(r, 3);
    TowerPreset v = p;
    v.pattern = "vertical";
    v.solid = 0.7;
    band(out, r2, H, H + 5, v);
    cap(out, r2, H + 5, p.wall);
    const Ring r3 = inset(r2, 3);
    v.solid = 0.8;
    band(out, r3, H + 5, H + 9, v);
    cap(out, r3, H + 9, p.wall);
  } else if (p.crown == "mast") {  // :156
    box(out, cx, H + 12, cz, 0.6, 12, 0.6, Rgb{0.6, 0.6, 0.62}, 0);
  } else if (p.crown == "lantern") {  // :158
    const Ring r2 = inset(r, jsMin(6, jsMax(2, std::sqrt(fit.hx * fit.hz) * 0.35)));
    TowerPreset v = p;
    v.pattern = "vertical";
    v.solid = 0.5;
    band(out, r2, H, H + 6, v);
    cap(out, r2, H + 6, p.wall);
  }
}

}  // namespace sf_ring_tower_ts

// ---- the presets, one per building (heights from OSM; treatments from photographs) ----  // :169 TOWER_PRESETS
namespace sf_ring_tower_ts {
struct PresetRow { std::string key; TowerPreset p; };

inline const std::vector<PresetRow>& presetRows() {
  static const std::vector<PresetRow> R = {
    // :177 Hilton San Francisco Union Square, Tower 2 (1971): cream concrete, piers up the faces, a stepped top
    {"hiltonUnionSquare", {150, {0.87, 0.84, 0.76}, {0.26, 0.28, 0.31}, "vertical", 2.4, 0.5, std::vector<Setback>{{0.9, 2}}, "stepped", std::nullopt}},
    // :179 Parc 55 (1984): a bent slab banded floor by floor in pale concrete and dark glass
    {"parc55", {125, {0.84, 0.82, 0.78}, {0.2, 0.23, 0.27}, "horizontal", 3.1, 0.5, std::nullopt, "flat", std::nullopt}},
    // :181 Millennium Tower (2009): blue-grey glass in a fine grid, stepping in at the top
    {"millenniumTower", {197, {0.62, 0.66, 0.7}, {0.38, 0.47, 0.56}, "grid", 3.2, 0.18, std::vector<Setback>{{0.85, 3}, {0.93, 3}}, "flat", std::nullopt}},
    // :187 Moscone West (2003): a three-storey glass box under a thin overhanging roof
    {"mosconeWest", {50, {0.8, 0.82, 0.84}, {0.36, 0.5, 0.56}, "grid", 12, 0.12, std::nullopt, "flat", std::nullopt}},
  };
  return R;
}
}  // namespace sf_ring_tower_ts

namespace sf_ring_tower_ts {
// Builds one SF downtown tower by its TOWER_PRESETS key (ring-tower.ts:169); false when the key is not a preset.
inline bool has(const std::string& key) {
  for (const auto& r : presetRows()) if (r.key == key) return true;
  return false;
}

inline bool build(const std::string& key, MeshBuilder& out, const Fit& fit) {
  if (key == "mosconeWest" && moscone_hall::on() && blank_wall::more() && moscone_west::build(out, fit)) return true;   // (port) three storeys, not a tower
  for (const auto& r : presetRows()) if (r.key == key) { ringTower(out, fit, r.p); return true; }
  return false;
}
}  // namespace sf_ring_tower_ts
}  // namespace geo
