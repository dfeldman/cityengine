// landmarks/sf/mission-bay.ts:27-232 — frontWall + ucsfPritzker, dogpatchSawtooth, dogpatchBronzeBoxes, genentechHall, byersHall,
// gladstoneInstitutes, dropboxOwens. Line-by-line; `// mission-bay.ts:N`. (agent sfB7)
#pragma once
#include <algorithm>
#include <cmath>
#include <functional>
#include <string>
#include <vector>
#include "kit.hpp"
#include "tower.hpp"
#include "parts.hpp"
#include "../jsnum.hpp"
#include "../js_trig.hpp"

namespace geo {
namespace sf_mission_bay_ts {

const Rgb PANEL{0.8, 0.81, 0.8}, WHITE{0.93, 0.93, 0.91}, GLASS{0.42, 0.52, 0.55}, TERRACOTTA{0.72, 0.45, 0.28}, FIN{0.25, 0.24, 0.23}, STONE{0.84, 0.83, 0.79};  // :16-21
constexpr double NA = NAN;

// a TowerFace in one line (NAN = absent)
inline TowerFace F(FaceKind kind, const char* material, Rgb wall, std::optional<Rgb> glass, double pitch, double solid, double depth, double floor) {
  TowerFace f; f.kind = kind; f.material = material ? material : ""; f.wall = wall; f.glass = glass;
  if (!std::isnan(pitch)) f.pitch = pitch;
  if (!std::isnan(solid)) f.solid = solid;
  if (!std::isnan(depth)) f.depth = depth;
  if (!std::isnan(floor)) f.floor = floor;
  return f;
}
inline Tier T(double to, const TowerFace& f) { Tier t; t.to = to; t.face = f; return t; }
inline Tier Tc(double to, const TowerFace& f, double cd, double ch, Rgb cc) { Tier t = T(to, f); t.cornice = TierCornice{cd, ch, cc}; return t; }
inline Fit withHeight(const Fit& fit, double h) { Fit f = fit; f.height = h; return f; }

// parts.ts:580 edgeFacing (bearing 180)
inline int edgeFacing(const Ring& ring, double bearing = 180) {
  const double bx = jsSin((bearing * M_PI) / 180), bz = jsCos((bearing * M_PI) / 180);
  int best = 0;
  double score = -INFINITY;
  for (size_t i = 0; i < ring.size(); i++) {
    const P2 a = ring[i], b = ring[(i + 1) % ring.size()];
    double L = std::hypot(b.x - a.x, b.z - a.z); if (L == 0) L = 1;
    const double s = ((b.z - a.z) / L) * bx + (-(b.x - a.x) / L) * bz + L * 0.02;
    if (s > score) { score = s; best = (int)i; }
  }
  return best;
}

// mission-bay.ts:27
struct FrontWall {
  double L;
  EdgeAt e;
  void on(MeshBuilder& o, double u, double y, double out, double w, double h, double d, const Rgb& c, double tag) const {
    const double x = e.mid.x + e.tx * u + e.nx * out, z = e.mid.z + e.tz * u + e.nz * out;
    boxAlong(o, x, y, z, w / 2, h / 2, d / 2, e.heading, c, tag);
  }
};
inline FrontWall frontWall(const Fit& fit) {
  const Ring ring = towerRing(fit);
  const EdgeAt e = edgeAt(ring, edgeFacing(ring, 0));
  return FrontWall{e.L, e};
}

// mission-bay.ts:45
inline void ucsfPritzker(MeshBuilder& out, const Fit& fit) {
  const double H = 23;
  const double hx = fit.hx, hz = fit.hz;
  TowerSpec s; s.height = H - 3.5;
  BaseSpec b; b.height = 4.2; b.face = F(FaceKind::curtain, "glass", STONE, GLASS, 3, NA, NA, 4.2); s.base = b;
  s.tiers = {T(H - 3.5, F(FaceKind::fins, "metal", PANEL, Rgb{0.55, 0.62, 0.64}, 1.2, 0.7, 0.08, 3.8))};
  s.roof = Rgb{0.5, 0.5, 0.5};
  tower(out, withHeight(fit, H - 3.5), s);
  const double metal = surfaceTag("metal"), glass = surfaceTag("glass");
  box(out, 0, H - 1.75, 0, hx - 1.2, 1.75, hz - 1.2, GLASS, glass);
  box(out, 0, H + 0.05, 0, hx - 1.2, 0.06, hz - 1.2, Rgb{0.5, 0.5, 0.49}, 0);
  for (double sx : {-1.0, 1.0}) box(out, sx * (hx - 1.1), H + 0.15, 0, 0.12, 0.15, hz - 1.0, WHITE, metal);
  for (double sz : {-1.0, 1.0}) box(out, 0, H + 0.15, sz * (hz - 1.1), hx - 1.0, 0.15, 0.12, WHITE, metal);
  const FrontWall f = frontWall(fit);
  for (double u = -f.L / 2 + 2; u < f.L * 0.2; u += 0.45) f.on(out, u, 12, 0.12, 0.1, 12, 0.24, FIN, metal);
  const double cu = f.L / 2 - 5, w = 4.6, y0 = 4.2, y1 = H - 3.5;
  f.on(out, cu, (y0 + y1) / 2, 0.6, 2 * w + 0.6, y1 - y0, 1.2, WHITE, metal);
  f.on(out, cu + 1.2, (y0 + y1) / 2 - 0.2, 1.22, 2 * w - 2.8, y1 - y0 - 1, 0.08, GLASS, glass);
  f.on(out, cu - w + 1.1, (y0 + y1) / 2 - 0.2, 1.22, 1.8, y1 - y0 - 1, 0.1, TERRACOTTA, 0);
  for (double y : {y0 + 4.1, y0 + 7.9}) f.on(out, cu + 1.2, y, 1.7, 2 * w - 2.6, 0.1, 1.1, PANEL, metal);
  for (double x : {-hx * 0.3, hx * 0.1}) for (double sg : {-1.0, 1.0}) box(out, x + sg * 1.2, H + 1.4, 0, 0.06, 1.4, 1.2, PANEL, metal);
}

// mission-bay.ts:78
inline void dogpatchSawtooth(MeshBuilder& out, const Fit& fit) {
  const double H = 15;
  const double hx = fit.hx, hz = fit.hz;
  TowerSpec s; s.height = H;
  BaseSpec b; b.height = 4; b.face = F(FaceKind::curtain, "glass", WHITE, Rgb{0.3, 0.32, 0.34}, 3.2, NA, NA, 4); b.canopy = BaseSpec::Canopy{1.0, Rgb{0.72, 0.15, 0.14}}; s.base = b;
  s.tiers = {T(H, F(FaceKind::punched, "stucco", Rgb{0.72, 0.62, 0.55}, Rgb{0.3, 0.33, 0.36}, 3.0, 0.55, NA, 3.6))};
  s.roof = Rgb{0.6, 0.58, 0.55};
  tower(out, withHeight(fit, H), s);
  const double metal = surfaceTag("metal"), glass = surfaceTag("glass");
  const Rgb LIME{0.6, 0.72, 0.25}, BROWN{0.5, 0.3, 0.2};
  const FrontWall f = frontWall(fit);
  int k = 0;
  for (double u = -f.L / 2 + 4; u < f.L / 2 - 3; u += 7, k++) {
    const double y0 = (k % 2) ? 4.5 : 8, y1 = y0 + 6.5;
    f.on(out, u, (y0 + y1) / 2, 0.6, 4.8, y1 - y0, 1.2, LIME, metal);
    f.on(out, u, (y0 + y1) / 2, 1.22, 3.8, y1 - y0 - 0.8, 0.06, GLASS, glass);
    f.on(out, u + 2.5, (y0 + y1) / 2, 0.4, 0.6, y1 - y0, 0.8, BROWN, metal);
  }
  const double n = jsMax(2, std::round((2 * hx) / 7));
  const double w = (2 * hx) / n;
  for (int i = 0; i < n; i++) {
    const double x0 = -hx + i * w;
    roof(out, x0, x0 + w, -hz * 0.8, hz * 0.95, H, 3.2, w / 2, 0, WHITE);
    box(out, x0 + w / 2, H + 1.0, hz * 0.95 + 0.02, w * 0.25, 0.5, 0.02, GLASS, glass);
  }
}

// mission-bay.ts:112
inline void dogpatchBronzeBoxes(MeshBuilder& out, const Fit& fit) {
  const double H = 20;
  const Rgb BRONZE{0.24, 0.19, 0.15};
  TowerSpec s; s.height = H;
  BaseSpec b; b.height = 4.5; b.face = F(FaceKind::fins, "metal", BRONZE, Rgb{0.25, 0.3, 0.32}, 1.4, 0.25, 0.2, 4.5); s.base = b;
  s.tiers = {T(H, F(FaceKind::curtain, "metal", BRONZE, Rgb{0.32, 0.4, 0.45}, 2.4, NA, NA, 3.1))};
  s.roof = Rgb{0.32, 0.3, 0.28};
  tower(out, withHeight(fit, H), s);
  const double metal = surfaceTag("metal"), glass = surfaceTag("glass");
  const FrontWall f = frontWall(fit);
  for (int fl = 0; fl < 5; fl++) {
    const double y = 4.5 + fl * 3.1;
    if (y + 3.1 > H) break;
    for (double u = -f.L / 2 + 2 + (fl % 2) * 3.5; u < f.L / 2 - 2; u += 7) {
      f.on(out, u, y + 1.55, 0.75, 3, 3.1, 1.5, BRONZE, metal);
      f.on(out, u, y + 1.6, 1.52, 2.5, 2.5, 0.06, GLASS, glass);
    }
  }
  f.on(out, f.L / 2 - 2, 2.25, 0.05, 4, 4.5, 0.16, Rgb{0.36, 0.5, 0.44}, surfaceTag("tile"));
}

// mission-bay.ts:141
inline void genentechHall(MeshBuilder& out, const Fit& fit) {
  const double H = 30;
  const Rgb STONE_PINK{0.78, 0.7, 0.66};
  TowerSpec s; s.height = H;
  BaseSpec b; b.height = 4.5; b.face = F(FaceKind::punched, "granite", Rgb{0.4, 0.38, 0.37}, Rgb{0.18, 0.24, 0.26}, 3.2, 0.5, NA, 4.5); s.base = b;
  TowerFace t0 = F(FaceKind::punched, "ashlar", STONE_PINK, Rgb{0.2, 0.42, 0.46}, 3.4, 0.42, NA, 4.2); t0.head = "architrave";
  s.tiers = {T(H - 4.5, t0), Tc(H, F(FaceKind::punched, "ashlar", STONE_PINK, Rgb{0.2, 0.42, 0.46}, 3.4, 0.6, NA, 4.5), 0.4, 0.5, Rgb{0.7, 0.62, 0.58})};
  s.roof = Rgb{0.5, 0.48, 0.46};
  s.penthouse = 2;
  tower(out, withHeight(fit, H), s);
}

// mission-bay.ts:161
inline void byersHall(MeshBuilder& out, const Fit& fit) {
  const double H = 30;
  TowerSpec s; s.height = H - 1;
  BaseSpec b; b.height = 4.5; b.face = F(FaceKind::curtain, "glass", Rgb{0.3, 0.36, 0.38}, Rgb{0.2, 0.34, 0.38}, 2, NA, NA, 4.5); s.base = b;
  s.tiers = {T(H - 1, F(FaceKind::bands, "ashlar", Rgb{0.88, 0.86, 0.82}, Rgb{0.18, 0.36, 0.4}, NA, 0.3, NA, 4.6))};
  s.roof = Rgb{0.45, 0.45, 0.45};
  tower(out, withHeight(fit, H - 1), s);
  const Ring ring = towerRing(fit);
  double cx = 0, cz = 0;
  for (const P2& p : ring) { cx += p.x / ring.size(); cz += p.z / ring.size(); }
  Ring lid;
  for (const P2& p : ring) { double d = std::hypot(p.x - cx, p.z - cz); if (d == 0) d = 1; lid.push_back({p.x + ((p.x - cx) / d) * 2, p.z + ((p.z - cz) / d) * 2}); }
  const double conc = surfaceTag("concrete");
  for (size_t i = 1; i + 1 < lid.size(); i++) {
    out.quad({V3{lid[0].x, H, lid[0].z}, V3{lid[i].x, H, lid[i].z}, V3{lid[i + 1].x, H, lid[i + 1].z}, V3{lid[i + 1].x, H, lid[i + 1].z}}, V3{0, 1, 0}, UVQ, Rgb{0.6, 0.6, 0.59}, conc);
    out.quad({V3{lid[i + 1].x, H - 0.6, lid[i + 1].z}, V3{lid[i + 1].x, H - 0.6, lid[i + 1].z}, V3{lid[i].x, H - 0.6, lid[i].z}, V3{lid[0].x, H - 0.6, lid[0].z}}, V3{0, -1, 0}, UVQ, Rgb{0.62, 0.62, 0.6}, conc);
  }
  for (size_t i = 0; i < lid.size(); i++) {
    const P2 a = lid[i], b2 = lid[(i + 1) % lid.size()];
    double L = std::hypot(b2.x - a.x, b2.z - a.z); if (L == 0) L = 1;
    out.quad({V3{a.x, H - 0.6, a.z}, V3{b2.x, H - 0.6, b2.z}, V3{b2.x, H, b2.z}, V3{a.x, H, a.z}}, V3{(b2.z - a.z) / L, 0, -(b2.x - a.x) / L}, UVQ, Rgb{0.9, 0.9, 0.88}, conc);
  }
}

// mission-bay.ts:190
inline void gladstoneInstitutes(MeshBuilder& out, const Fit& fit) {
  const double H = (fit.height > 25 && fit.height < 50) ? fit.height : 41;
  const Rgb BRONZE_GLASS{0.48, 0.42, 0.34};
  TowerSpec s; s.height = H - 5;
  BaseSpec b; b.height = 4.5; b.face = F(FaceKind::curtain, "glass", Rgb{0.3, 0.28, 0.25}, Rgb{0.32, 0.3, 0.27}, 3, NA, NA, 4.5); s.base = b;
  s.tiers = {Tc(H - 5, F(FaceKind::curtain, "glass", Rgb{0.36, 0.33, 0.29}, BRONZE_GLASS, 3.6, NA, NA, 4.6), 1.4, 0.5, Rgb{0.55, 0.53, 0.5})};
  s.roof = Rgb{0.56, 0.55, 0.53};
  tower(out, withHeight(fit, H - 5), s);
  const Ring ring = towerRing(fit);
  double cx = 0, cz = 0;
  for (const P2& p : ring) { cx += p.x / ring.size(); cz += p.z / ring.size(); }
  Ring back;
  for (const P2& p : ring) back.push_back({cx + (p.x - cx) * 0.8, cz + (p.z - cz) * 0.8});
  TowerSpec s2; s2.height = 5;
  s2.tiers = {T(5, F(FaceKind::bands, "metal", Rgb{0.72, 0.71, 0.68}, Rgb{0.4, 0.4, 0.4}, NA, 0.7, NA, 1.2))};
  s2.roof = Rgb{0.5, 0.5, 0.5};
  Fit f2 = fit; f2.ring = back; f2.height = 5;
  tower(out, f2, s2);
}

// mission-bay.ts:211
inline void dropboxOwens(MeshBuilder& out, const Fit& fit) {
  const double H = (fit.height > 30 && fit.height < 60) ? fit.height : 48;
  TowerSpec s; s.height = H;
  BaseSpec b; b.height = 5; b.face = F(FaceKind::curtain, "glass", Rgb{0.75, 0.77, 0.78}, Rgb{0.3, 0.45, 0.48}, 4, NA, NA, 5); s.base = b;
  Tier t1 = T(H, F(FaceKind::curtain, "metal", Rgb{0.32, 0.27, 0.22}, Rgb{0.26, 0.28, 0.28}, 2.2, NA, NA, 4.0)); t1.inset = 2.5;
  s.tiers = {T(H * 0.72, F(FaceKind::curtain, "glass", Rgb{0.86, 0.88, 0.88}, Rgb{0.32, 0.5, 0.52}, 1.5, NA, NA, 4.0)), t1};
  s.roof = Rgb{0.4, 0.38, 0.36};
  tower(out, withHeight(fit, H), s);
}

inline bool has(const std::string& key) {
  static const char* const K[] = {"ucsfPritzker", "dogpatchSawtooth", "dogpatchBronzeBoxes", "genentechHall", "byersHall", "gladstoneInstitutes", "dropboxOwens"};
  for (const char* k : K) if (key == k) return true;
  return false;
}
inline bool build(const std::string& key, MeshBuilder& out, const Fit& fit) {
  if (key == "ucsfPritzker") { ucsfPritzker(out, fit); return true; }
  if (key == "dogpatchSawtooth") { dogpatchSawtooth(out, fit); return true; }
  if (key == "dogpatchBronzeBoxes") { dogpatchBronzeBoxes(out, fit); return true; }
  if (key == "genentechHall") { genentechHall(out, fit); return true; }
  if (key == "byersHall") { byersHall(out, fit); return true; }
  if (key == "gladstoneInstitutes") { gladstoneInstitutes(out, fit); return true; }
  if (key == "dropboxOwens") { dropboxOwens(out, fit); return true; }
  return false;
}

}  // namespace sf_mission_bay_ts
}  // namespace geo
