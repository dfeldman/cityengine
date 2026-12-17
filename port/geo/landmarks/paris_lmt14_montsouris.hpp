// lmT14: paris/museums/reservoir-montsouris.ts (reservoirMontsouris), paris/museums/rotonde-villette.ts (rotondeVillette). `// file.ts:N` tags. Names in geo::lmt14.
#pragma once
#include <algorithm>
#include <array>
#include <cmath>
#include <functional>
#include <string>
#include <vector>
#include "fit.hpp"
#include "jsnum.hpp"
#include "js_trig.hpp"
#include "kit.hpp"
#include "column.hpp"
#include "models.hpp"
#include "parts.hpp"
#include "paris_palaces_common.hpp"
#include "paris_museums_modern.hpp"
#include "paris_rivegauche_common.hpp"

namespace geo {
namespace lmt14 {
namespace montsouris_ts {
constexpr double HX = 152.4, HZ = 82.6;  // reservoir-montsouris.ts:11
constexpr double PAVILIONS[3][4] = {{-34.5, -75.7, 4.7, 2.9}, {21.4, -73.9, 4.6, 3}, {-144.2, -56.6, 3, 7.6}};  // reservoir-montsouris.ts:20
inline const Rgb GRASS{0.33, 0.47, 0.2}, BANK{0.29, 0.43, 0.18}, MEULIERE{0.56, 0.48, 0.38}, BRICK{0.56, 0.28, 0.21};
// reservoir-montsouris.ts:78 One keeper's pavilion
inline void pavilion(MeshBuilder& out, double x, double z, double hx, double hz) {
  const Rgb stone{0.72, 0.65, 0.52}, cut{0.84, 0.8, 0.7}, glass{0.3, 0.37, 0.42}, iron{0.12, 0.13, 0.14};
  const double y0 = 4, y1 = 9.6, y2 = 13;
  block(out, x - hx, x + hx, z - hz, z + hz, 0, y0, MEULIERE);
  block(out, x - hx, x + hx, z - hz, z + hz, y0, y1, stone);
  for (double sx : {-1.0, 1.0}) for (double sz : {-1.0, 1.0}) block(out, x + sx * hx - 0.3, x + sx * hx + 0.3, z + sz * hz - 0.3, z + sz * hz + 0.3, y0, y1, cut);
  block(out, x - hx - 0.3, x + hx + 0.3, z - hz - 0.3, z + hz + 0.3, y0 - 0.35, y0, cut);
  block(out, x - hx - 0.35, x + hx + 0.35, z - hz - 0.35, z + hz + 0.35, y1 - 0.4, y1, cut);
  for (double s : {-1.0, 1.0}) {
    for (double t : {-hx * 0.5, hx * 0.5}) block(out, x + t - 0.7, x + t + 0.7, z + s * hz - 0.04, z + s * hz + 0.04, 5.2, 8.4, glass);
    for (double t : {-hz * 0.5, hz * 0.5}) block(out, x + s * hx - 0.04, x + s * hx + 0.04, z + t - 0.7, z + t + 0.7, 5.2, 8.4, glass);
  }
  for (double s : {-1.0, 1.0}) {
    block(out, x - hx - 0.25, x + hx + 0.25, z + s * (hz + 0.25) - 0.03, z + s * (hz + 0.25) + 0.03, y1, y1 + 1, iron);
    block(out, x + s * (hx + 0.25) - 0.03, x + s * (hx + 0.25) + 0.03, z - hz - 0.25, z + hz + 0.25, y1, y1 + 1, iron);
  }
  const double lx = hx - 0.9;
  const double lz = hz - 0.9;
  block(out, x - lx, x + lx, z - lz, z + lz, y1, y2, glass);
  for (double t : {-1.0, -0.5, 0.0, 0.5, 1.0}) {
    for (double s : {-1.0, 1.0}) {
      block(out, x + t * lx - 0.09, x + t * lx + 0.09, z + s * lz - 0.1, z + s * lz + 0.1, y1, y2, cut);
      block(out, x + s * lx - 0.1, x + s * lx + 0.1, z + t * lz - 0.09, z + t * lz + 0.09, y1, y2, cut);
    }
  }
  block(out, x - lx - 0.8, x + lx + 0.8, z - lz - 0.8, z + lz + 0.8, y2, y2 + 0.4, cut);
  roof(out, x - lx - 0.8, x + lx + 0.8, z - lz - 0.8, z + lz + 0.8, y2 + 0.4, 1.1, jsMin(lx, lz) + 0.8, jsMin(lx, lz) + 0.8, {0.33, 0.35, 0.37});
  prism(out, x, z, y2 + 1.4, y2 + 2.1, 0.1, 6, cut, 0, 0.03);
}
// reservoir-montsouris.ts:41
inline void draw(MeshBuilder& out) {
  static const Ring WALL = palaces::pts({-143.5, 54.5, -146.9, 24.3, -145, -25.1, -144.5, -39.7, -152.4, -43.5, -151.7, -71, -143.4, -74.8, -130.7, -82.6, 136.4, -77.9, 140, -51.4, 148, -50.5, 145.7, -25.8, 142.8, -26, 140.7, -5,
    145.5, -4.6, 146.9, -20.4, 152.4, -19.6, 150.3, 0, 140.1, -0.2, 139.6, 4.6, 149.7, 5.7, 149.1, 11.7, 140.4, 10.7, 138.4, 29.6, 133.1, 34.6, 146.6, 36, 143.6, 62.9, 138, 68.6, 115.3, 73.9, 108, 76.2, 80.9, 75.6, 61.2, 72.6, 56.9, 68,
    44.1, 71, -81.3, 68.1, -77.4, 77.5, -99.4, 82.6, -98.9, 77.2, -103.6, 63.5, -112.4, 63.2, -138.5, 67.2});  // reservoir-montsouris.ts:14
  static const Ring CREST = palaces::pts({-128, 44, -132, -60, -118, -66, 124, -62, 128, 54, 104, 60, -126, 54});
  const double H = 3.8;
  const double C = 10;
  const Ring r = modern_ts::wound({WALL})[0];
  for (size_t i = 0; i < r.size(); i++) {  // reservoir-montsouris.ts:46
    const EdgeAt e = edgeAt(r, (int)i);
    out.quad({{{e.a.x, 0, e.a.z}, {e.b.x, 0, e.b.z}, {e.b.x, H, e.b.z}, {e.a.x, H, e.a.z}}}, {e.nx, 0, e.nz}, UVQ, MEULIERE, 0);
  }
  using rivegauche_ts::ribbons;
  ribbons(out, {WALL}, {{0.9, 0.98}, {1.8, 1.88}, {2.7, 2.78}}, shade(MEULIERE, 0.78), 0.03, 0, 3);
  ribbons(out, {WALL}, {{0, 0.4}}, shade(MEULIERE, 0.72), 0.05, 0, 3);
  ribbons(out, {WALL}, {{H - 0.4, H}}, BRICK, 0.08, 0, 2);
  ribbons(out, {WALL}, {{H + 0.95, H + 1.02}}, {0.13, 0.14, 0.15}, -0.2, 0, 3);
  capPolygonWithHoles(out, modern_ts::wound({r, CREST}), H, BANK, 0);  // reservoir-montsouris.ts:58
  const Ring crest = modern_ts::wound({CREST})[0];
  const size_t k = crest.size();
  const Ring outerLine = modern_ts::wound({palaces::pts({-140, 50, -143, -70, -128, -77, 134, -74, 138, 64, 112, 69, -135, 62})})[0];
  for (size_t i = 0; i < k; i++) {
    const P2 a = outerLine[i];
    const P2 b = outerLine[(i + 1) % k];
    const P2 c = crest[(i + 1) % k];
    const P2 d = crest[i];
    const EdgeAt e = edgeAt(outerLine, (int)i);
    out.quad({{{a.x, H - 0.05, a.z}, {b.x, H - 0.05, b.z}, {c.x, C, c.z}, {d.x, C, d.z}}}, {e.nx * 0.6, 0.8, e.nz * 0.6}, UVQ, BANK, 0);
  }
  capPolygonWithHoles(out, {crest}, C, GRASS, 0);
  for (const auto& pv : PAVILIONS) pavilion(out, pv[0], pv[1], pv[2], pv[3]);
}
}  // namespace montsouris_ts

// reservoir-montsouris.ts:36
inline void reservoirMontsouris(MeshBuilder& out, const Fit& fit) {
  palaces::fitted(out, fit, montsouris_ts::HX, montsouris_ts::HZ, [](MeshBuilder& q) { montsouris_ts::draw(q); });
}

namespace rotonde_ts {
using palaces::archOn; using palaces::rectOn; using palaces::slabOn;
constexpr double H = 17.8;  // rotonde-villette.ts:9
// rotonde-villette.ts:28
inline void draw(MeshBuilder& out) {
  using palaces::Pal;
  const Pal p = palaces::palette("#dccfae", "#50575b");
  const double W = 14.5;
  const double E = 11.6;
  MeshBuilder f;
  {
    for (double y = 1.3; y < E - 1.2; y += 0.7) rectOn(f, Face::mz, -W, -W, W, y - 0.05, y + 0.04, p.deep, 0.03);  // rotonde-villette.ts:34
    for (double x : {-11.8, 11.8}) {
      archOn(f, Face::mz, -W, x, 3.2, 2.6, 3.6, p.glass, 0.06);
      rectOn(f, Face::mz, -W, x - 1.7, x + 1.7, 3.05, 3.2, p.trim, 0.09);
    }
    const double d = -17.8;
    for (int i = 0; i < 3; i++) block(f, -9.4 + i * 0.25, 9.4 - i * 0.25, d - 0.7 + i * 0.35, -W, 0, 0.3 * (i + 1), shade(p.stone, 0.88 + (i % 2) * 0.05));
    const double y0 = 0.9;
    const double y1 = 8.8;
    rectOn(f, Face::mz, -W, -8, 8, y0, y1, shade(p.stone, 0.74), 0.02);
    rectOn(f, Face::mz, -W, -2.2, 2.2, y0, 6.1, p.dark, 0.05);
    for (double x : {-7.6, -3.8, 0.0, 3.8, 7.6}) {
      if (x == 0) continue;
      for (double z : {d + 0.8, d + 2.7}) {
        for (int k = 0; k < 8; k++) {
          const double a = y0 + ((double)k / 8) * (y1 - y0 - 0.3);
          const double b = y0 + ((double)(k + 1) / 8) * (y1 - y0 - 0.3);
          const double w = k % 2 == 0 ? 0.62 : 0.5;
          block(f, x - w, x + w, z - w, z + w, a, b, k % 2 == 0 ? p.stone : shade(p.stone, 0.9));
        }
        block(f, x - 0.72, x + 0.72, z - 0.72, z + 0.72, y1 - 0.3, y1, p.trim);
      }
    }
    block(f, -8.6, 8.6, d, -W, y1, y1 + 1.2, p.trim);  // rotonde-villette.ts:60
    block(f, -8.9, 8.9, d - 0.3, -W, y1 + 1.2, y1 + 1.55, shade(p.trim, 1.03));
    block(f, -8.6, 8.6, d, -W, y1 - 0.04, y1, shade(p.stone, 0.68));
    pediment(f, -9.1, 9.1, d - 0.32, y1 + 1.55, 2.9, 3.6, p.stone);
    const double yp = y1 + 1.55;
    f.quad({{{-9.1, yp + 0.08, d - 0.3}, {0, yp + 2.98, d - 0.3}, {0, yp + 2.98, -W + 0.2}, {-9.1, yp + 0.08, -W + 0.2}}}, {-0.3, 0.95, 0}, UVQ, p.slate, 0);
    f.quad({{{0, yp + 2.98, d - 0.3}, {9.1, yp + 0.08, d - 0.3}, {9.1, yp + 0.08, -W + 0.2}, {0, yp + 2.98, -W + 0.2}}}, {0.3, 0.95, 0}, UVQ, p.slate, 0);
    slabOn(f, Face::mz, -W, -W, W, 0, 0.9, 0.18, shade(p.stone, 0.82));
    slabOn(f, Face::mz, -W, -W - 0.2, W + 0.2, E, E + 0.8, 0.4, p.trim);
  }
  block(out, -W, W, -W, W, 0, E + 2, p.stone);
  fourSides(out, f);
  block(out, -W + 0.3, W - 0.3, -W + 0.3, W - 0.3, E + 0.8, E + 2.4, p.stone);
  const double R = 10.2;  // rotonde-villette.ts:77
  const double y0 = E + 2.4;
  const double y1 = y0 + 6.2;
  prism(out, 0, 0, y0 - 0.4, y1 + 0.1, R - 1, 24, shade(p.stone, 0.72), 0, R - 1);
  prism(out, 0, 0, y0 - 0.1, y0 + 0.25, R + 0.5, 24, p.trim, 0, R + 0.5);
  const int n = 20;
  for (int i = 0; i < n; i++) {
    const double a = ((double)i / n) * M_PI * 2;
    const double sx = jsSin(a);
    const double cz = jsCos(a);
    const double tx = cz;
    const double tz = -sx;
    for (double s : {-1.0, 1.0}) {
      const double cx = sx * (R - 0.1) + tx * s * 0.42;
      const double cy = cz * (R - 0.1) + tz * s * 0.42;
      ColumnOpts co; co.order = ColumnOrder::tuscan; co.tier = ColumnTier::far; co.tag = 0; co.trim = p.trim;
      classicalColumn(out, cx, cy, y0 + 0.25, y1 - 0.2, 0.2, p.stone, co);
    }
    const double b = a + M_PI / n;
    const double mx = jsSin(b) * (R - 0.85);
    const double mz = jsCos(b) * (R - 0.85);
    const V3 nn{jsSin(b), 0, jsCos(b)};
    const double tt[2] = {jsCos(b), -jsSin(b)};
    auto Q = [&](double u, double y) -> V3 { return {mx + tt[0] * u + nn[0] * 0.02, y, mz + tt[1] * u + nn[2] * 0.02}; };
    out.quad({{Q(-1.0, y0 + 0.2), Q(1.0, y0 + 0.2), Q(1.0, y1 - 1.0), Q(-1.0, y1 - 1.0)}}, nn, UVQ, p.dark, 0);
    for (int k = 0; k < 4; k++) {
      const double a0 = ((double)k / 4) * M_PI;
      const double a1 = ((double)(k + 1) / 4) * M_PI;
      out.quad({{Q(0, y1 - 1.0), Q(jsCos(a0) * 1.0, y1 - 1.0 + jsSin(a0) * 0.9), Q(jsCos(a1) * 1.0, y1 - 1.0 + jsSin(a1) * 0.9), Q(0, y1 - 1.0)}}, nn, UVQ, p.dark, 0);
    }
  }
  prism(out, 0, 0, y1 - 0.2, y1 + 0.75, R + 0.35, 24, p.trim, 0, R + 0.35);
  prism(out, 0, 0, y1 + 0.75, y1 + 1.5, R + 0.1, 24, p.stone, 0, R + 0.1, true);
  prism(out, 0, 0, y1 + 1.52, y1 + 3.4, R - 0.1, 24, p.slate, 0, R * 0.28);
  prism(out, 0, 0, y1 + 3.4, y1 + 3.75, R * 0.28, 12, p.lead, 0, R * 0.26, true);
}
}  // namespace rotonde_ts

// rotonde-villette.ts:24
inline void rotondeVillette(MeshBuilder& out, const Fit& fit) {
  palaces::fitted(out, fit, rotonde_ts::H, rotonde_ts::H, [](MeshBuilder& q) { rotonde_ts::draw(q); });
}

inline bool montHas(const std::string& k) { return k == "reservoirMontsouris" || k == "rotondeVillette"; }
inline bool montBuild(const std::string& k, MeshBuilder& out, const Fit& fit) {
  if (k == "reservoirMontsouris") reservoirMontsouris(out, fit);
  else if (k == "rotondeVillette") rotondeVillette(out, fit);
  else return false;
  return true;
}

}  // namespace lmt14
}  // namespace geo
