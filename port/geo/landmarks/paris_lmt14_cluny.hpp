// lmT14: paris/batch4/cluny.ts (hotelDeCluny). `// cluny.ts:N` tags. Names in geo::lmt14.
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
#include "models.hpp"
#include "paris_palaces_common.hpp"
#include "paris_batch4_hotels.hpp"

namespace geo {
namespace lmt14 {
namespace cluny_ts {
using palaces::pedimentOn; using palaces::rectOn; using palaces::slabOn;
// cluny.ts:15
inline const Rgb S = hex("#928c7f"), T = hex("#aaa292"), SLATE = hex("#454c52"), GLASS{0.13, 0.15, 0.17}, DARK = hex("#201d1a"), PALE = hex("#aca38f");
inline const double tag = surfaceTag("ashlar"), rock = surfaceTag("rock"), metal = surfaceTag("metal");
// batch2/tag.ts:5 block with a surface tag
inline void tblock(MeshBuilder& out, double x0, double x1, double z0, double z1, double y0, double y1, const Rgb& colour, double tg = 0) {
  box(out, (x0 + x1) / 2, (y0 + y1) / 2, (z0 + z1) / 2, (x1 - x0) / 2, (y1 - y0) / 2, (z1 - z0) / 2, colour, tg);
}
// cluny.ts:19 A cross-mullioned window
inline void cross(MeshBuilder& q, double t, double y, double w, double h) {
  rectOn(q, Face::mz, 0, t - w / 2 - 0.22, t + w / 2 + 0.22, y - 0.2, y + h + 0.26, T, 0.05);
  rectOn(q, Face::mz, 0, t - w / 2, t + w / 2, y, y + h, GLASS, 0.07);
  tblock(q, t - 0.05, t + 0.05, -0.14, -0.08, y, y + h, T);
  tblock(q, t - w / 2, t + w / 2, -0.14, -0.08, y + h * 0.6 - 0.05, y + h * 0.6 + 0.05, T);
  tblock(q, t - w / 2 - 0.4, t + w / 2 + 0.4, -0.18, 0, y + h + 0.14, y + h + 0.3, T);
}
// cluny.ts:29 A flamboyant lucarne
inline void lucarne(MeshBuilder& q, double t, double y, double w = 1.5, double h = 2.6) {
  tblock(q, t - w / 2 - 0.3, t + w / 2 + 0.3, -0.1, 0.9, y, y + h, T, tag);
  rectOn(q, Face::mz, -0.1, t - w / 2, t + w / 2, y + 0.25, y + h - 0.35, GLASS, 0.05);
  tblock(q, t - 0.05, t + 0.05, -0.2, -0.15, y + 0.25, y + h - 0.35, T);
  tblock(q, t - w / 2, t + w / 2, -0.2, -0.15, y + (h - 0.1) * 0.6, y + (h - 0.1) * 0.6 + 0.09, T);
  pedimentOn(q, Face::mz, -0.1, t - w / 2 - 0.3, t + w / 2 + 0.3, y + h, 2.4, 0.2, T);
  for (double s : {-1.0, 1.0}) prism(q, t + s * (w / 2 + 0.3), -0.1, y + h - 0.4, y + h + 1.5, 0.15, 4, T, tag, 0.03);
  prism(q, t, -0.1, y + h + 2.2, y + h + 3.4, 0.14, 4, T, tag, 0.02);
  roof(q, t - w / 2 - 0.1, t + w / 2 + 0.1, 0.2, 3, y + h - 0.1, 1.4, 0, 1.4, shade(SLATE, 0.94));
}
// cluny.ts:43 The pierced parapet along a wall head
inline void parapet(MeshBuilder& q, double x0, double x1, double y) {
  tblock(q, x0, x1, -0.3, 0.05, y, y + 0.2, T, tag);
  tblock(q, x0, x1, -0.3, 0.05, y + 0.85, y + 1.05, T, tag);
  for (double x = x0; x <= x1 + 0.01; x += 0.62) tblock(q, x - 0.06, x + 0.06, -0.26, 0, y + 0.2, y + 0.85, T, tag);
}
// cluny.ts:50
inline void wall(MeshBuilder& out, double x0, double x1, double z0, double z1, double y, double e) { tblock(out, x0, x1, z0, z1, y, e, S, rock); }
}  // namespace cluny_ts

// cluny.ts:52
inline void hotelDeCluny(MeshBuilder& out, const Fit& fit) {
  using namespace cluny_ts;
  using batch4_hotels::elevation;
  const double y = fit.grade ? *fit.grade : 0, E = y + 11, W = y + 8.8;
  MeshBuilder q;
  q.quad({{{-16, y + 0.08, 1.85}, {17, y + 0.08, 1.85}, {17, y + 0.08, -8.1}, {-16, y + 0.08, -15.9}}}, {0, 1, 0}, {{{0, 0}, {1, 0}, {1, 1}, {0, 1}}}, shade(PALE, 0.8), 0);  // cluny.ts:55
  wall(q, -17, 26, 1.85, 11.5, y, E);  // cluny.ts:57
  roof(q, -17.2, 26.2, 1.55, 11.8, E, 8.2, 0, 5.12, SLATE);
  wall(q, -22, -16, -18.8, 1.85, y, W);
  roof(q, -22.3, -15.7, -19, 2.2, W, 6.2, 3.3, 0, SLATE);
  wall(q, 17, 26, -8, 1.85, y, E - 1);
  roof(q, 16.7, 26.3, -8.2, 2.2, E - 1, 7.2, 4.8, 0, SLATE);
  wall(q, -15.5, -6.5, 11.5, 24, y, y + 10);
  roof(q, -15.8, -6.2, 11.3, 24.3, y + 10, 5, 4.8, 0, SLATE);
  elevation(q, {-16, 1.85}, {17, 1.85}, {0, -20}, [&](MeshBuilder& f, double L) {  // cluny.ts:67
    tblock(f, -L / 2, L / 2, -0.04, 0.2, 0, 11, S, rock);
    slabOn(f, Face::mz, 0, -L / 2, L / 2, 4.7, 4.95, 0.14, T);
    const int n = 7;
    for (int i = 0; i < n; i++) {
      const double t = -L / 2 + (i + 0.5) * (L / n);
      if (std::fabs(t - 5.5) > 2.2) {
        cross(f, t, y + 0.9, 1.5, 2.9);
        cross(f, t, y + 5.8, 1.5, 3.4);
      }
      lucarne(f, t, E, 1.4, 2.5);
    }
    parapet(f, -L / 2, L / 2, E);
    slabOn(f, Face::mz, 0, -L / 2, L / 2, E - 0.4, E, 0.3, T);
    for (double t : {-6.4}) { rectOn(f, Face::mz, 0, t - 1.4, t + 1.4, y, y + 3.6, T, 0.05); pointedPane(f, -0.08, t, y, 2.1, 3.2, DARK); }
  });
  const double tx = 6, tz = 0.5, R = 2.5;  // cluny.ts:87
  prism(q, tx, tz, y, y + 18.4, R, 8, S, rock);
  prism(q, tx, tz, y + 18.4, y + 18.8, R + 0.25, 8, T, tag);
  prism(q, tx, tz, y + 18.8, y + 23.5, R + 0.1, 8, SLATE, metal, 0.15);
  prism(q, tx, tz, y + 23.3, y + 24.6, 0.1, 5, T, metal, 0.02);
  for (int k = 0; k < 6; k++) {
    const double a = -M_PI / 2 + (k - 1.5) * 0.42, h = y + 1.4 + k * 2.6, x = tx + jsCos(a) * (R + 0.02), z = tz + jsSin(a) * (R + 0.02);
    tblock(q, x - 0.5, x + 0.5, z - 0.35, z + 0.35, h, h + 1.7, T, tag);
    tblock(q, x - 0.34, x + 0.34, z - 0.39, z + 0.39, h + 0.12, h + 1.58, GLASS, 0);
  }
  elevation(q, {-16, -15}, {-16, 1.85}, {0, -7}, [&](MeshBuilder& f, double L) {  // cluny.ts:99
    tblock(f, -L / 2, L / 2, -0.04, 0.2, 0, 8.8, S, rock);
    for (int i = 0; i < 4; i++) {
      const double t = -L / 2 + (i + 0.5) * (L / 4);
      rectOn(f, Face::mz, 0, t - 1.75, t + 1.75, y, y + 4.6, shade(T, 0.97), 0.05);
      pointedPane(f, -0.09, t, y, 2.9, 4.2, DARK);
      cross(f, t, y + 5, 1.3, 2.5);
      lucarne(f, t, W, 1.2, 2);
    }
    parapet(f, -L / 2, L / 2, W);
  });
  elevation(q, {17, -8}, {17, 1.85}, {0, -7}, [&](MeshBuilder& f, double L) {  // cluny.ts:111
    tblock(f, -L / 2, L / 2, -0.04, 0.2, 0, E - y - 1, S, rock);
    cross(f, -1.8, y + 1, 1.4, 2.8); cross(f, 1.8, y + 1, 1.4, 2.8); cross(f, 0, y + 5.4, 1.5, 3);
    lucarne(f, 0, E - 1, 1.4, 2.4);
    parapet(f, -L / 2, L / 2, E - 1);
  });
  elevation(q, {-6, 11.5}, {26, 11.5}, {10, 30}, [&](MeshBuilder& f, double L) {  // cluny.ts:118
    for (int i = 0; i < 5; i++) { const double t = -L / 2 + (i + 0.5) * (L / 5); cross(f, t, y + 1.1, 1.4, 2.9); cross(f, t, y + 5.8, 1.4, 3.4); if (i % 2 == 0) lucarne(f, t, E, 1.3, 2.3); }
    slabOn(f, Face::mz, 0, -L / 2, L / 2, E - 0.4, E, 0.3, T);
  });
  elevation(q, {26, -8}, {26, 11.5}, {40, 0}, [&](MeshBuilder& f, double L) {  // cluny.ts:122
    for (int i = 0; i < 4; i++) { const double t = -L / 2 + (i + 0.5) * (L / 4); cross(f, t, y + 1.1, 1.3, 2.8); cross(f, t, y + 5.7, 1.3, 2.9); }
  });
  elevation(q, {-6.5, 11.5}, {-6.5, 24}, {10, 18}, [&](MeshBuilder& f, double L) { for (double t : {-L / 4, L / 4}) { rectOn(f, Face::mz, 0, t - 1.2, t + 1.2, y + 3.4, y + 8.9, T, 0.05); pointedPane(f, -0.08, t, y + 3.6, 1.9, 5, GLASS); } });  // cluny.ts:126
  prism(q, -11, 24.6, y + 3, y + 10, 2.4, 7, S, rock);
  prism(q, -11, 24.6, y + 0.4, y + 3, 0.9, 7, S, rock, 2.4);
  prism(q, -11, 24.6, y + 10, y + 13, 2.5, 7, SLATE, metal, 0.1);
  elevation(q, {-16, -15.9}, {17, -8.1}, {0, -40}, [&](MeshBuilder& f, double L) {  // cluny.ts:131
    const double H = 6.4;
    tblock(f, -L / 2, L / 2, 0, 0.75, y, y + H, S, rock);
    tblock(f, -L / 2, L / 2, -0.3, 0.75, y + H - 0.1, y + H + 0.25, T, tag);
    for (double x = -L / 2; x < L / 2 - 0.1; x += 0.8) tblock(f, x + 0.25, x + 0.55, -0.26, 0, y + H - 0.55, y + H - 0.1, T, tag);
    for (double x = -L / 2 + 0.2; x < L / 2 - 0.3; x += 1.9) tblock(f, x, x + 1.1, -0.3, 0.25, y + H + 0.25, y + H + 1.3, S, rock);
    const double g = 3.8;
    rectOn(f, Face::mz, 0, g - 2.3, g + 2.3, y, y + 5.8, T, 0.05);
    pointedPane(f, -0.09, g, y, 3.7, 5.3, hex("#3b2b1f"));
    tblock(f, g - 0.05, g + 0.05, -0.13, -0.09, y, y + 4.7, DARK);
    pointedPane(f, -0.09, g - 4.6, y, 1.5, 2.9, hex("#3b2b1f"));
    rectOn(f, Face::mz, 0, g - 5.5, g - 3.7, y, y + 3.3, T, 0.04);
    tblock(f, g - 2.6, g + 2.6, -0.3, 0.75, y + H + 0.25, y + H + 1.6, S, rock);
    pedimentOn(f, Face::mz, -0.3, g - 2.6, g + 2.6, y + H + 1.6, 1.2, 0.08, T);
  });
  const double cps[2][2] = {{-16, -15.9}, {17, -8.1}};  // cluny.ts:151
  for (const auto& cp : cps) prism(q, cp[0], cp[1], y, y + 8.6, 0.85, 8, S, rock);
  const size_t baseV = out.vertexCount();  // cluny.ts:152
  out.positions.insert(out.positions.end(), q.positions.begin(), q.positions.end());
  out.normals.insert(out.normals.end(), q.normals.begin(), q.normals.end());
  out.uvs.insert(out.uvs.end(), q.uvs.begin(), q.uvs.end());
  out.colors.insert(out.colors.end(), q.colors.begin(), q.colors.end());
  for (auto i : q.indices) out.indices.push_back((uint32_t)(baseV + i));
}

inline bool clunyHas(const std::string& k) { return k == "hotelDeCluny"; }
inline bool clunyBuild(const std::string& k, MeshBuilder& out, const Fit& fit) {
  if (k == "hotelDeCluny") hotelDeCluny(out, fit);
  else return false;
  return true;
}

}  // namespace lmt14
}  // namespace geo
