// landmarks/sf/mission-bay.ts:327-546 — lid, smithCardiovascular, helenDiller, missionHall, rutterCenter, garage450South, pierShed, hooperShed
// (+ parts.ts stripRoof), ucsfMissionBayHospital, ucsfMbCanopy. Line-by-line. (agent sfB7) Reuses sf_mission_bay_a.hpp helpers.
#pragma once
#include "sf_mission_bay_a.hpp"

namespace geo {
namespace sf_mission_bay_c_ts {
using namespace sf_mission_bay_ts;

// mission-bay.ts:327
inline void lid(MeshBuilder& out, const Fit& fit, double H, double over, const Rgb& edge, bool louvres = false) {
  const Ring ring = towerRing(fit);
  double cx = 0, cz = 0;
  for (const P2& p : ring) { cx += p.x / ring.size(); cz += p.z / ring.size(); }
  Ring L;
  for (const P2& p : ring) { double d = std::hypot(p.x - cx, p.z - cz); if (d == 0) d = 1; L.push_back({p.x + ((p.x - cx) / d) * over, p.z + ((p.z - cz) / d) * over}); }
  for (size_t i = 1; i + 1 < L.size(); i++)
    out.quad({V3{L[0].x, H, L[0].z}, V3{L[i].x, H, L[i].z}, V3{L[i + 1].x, H, L[i + 1].z}, V3{L[i + 1].x, H, L[i + 1].z}}, V3{0, 1, 0}, UVQ, Rgb{0.5, 0.5, 0.49}, 0);
  const double metal = surfaceTag("metal");
  for (size_t i = 0; i < L.size(); i++) {
    const P2 a = L[i], b = L[(i + 1) % L.size()];
    double len = std::hypot(b.x - a.x, b.z - a.z); if (len == 0) len = 1;
    const V3 n{(b.z - a.z) / len, 0, -(b.x - a.x) / len};
    out.quad({V3{a.x, H - 0.7, a.z}, V3{b.x, H - 0.7, b.z}, V3{b.x, H, b.z}, V3{a.x, H, a.z}}, n, UVQ, edge, metal);
    if (louvres) for (int k = 1; k <= 4; k++) {
      const double y = H - 0.7 - k * 0.35;
      out.quad({V3{a.x, y, a.z}, V3{b.x, y, b.z}, V3{b.x, y + 0.12, b.z}, V3{a.x, y + 0.12, a.z}}, n, UVQ, edge, metal);
    }
  }
}

inline void smithCardiovascular(MeshBuilder& out, const Fit& fit) {  // :352
  const double H = (fit.height > 15 && fit.height < 45) ? fit.height : 31;
  TowerSpec s; s.height = H - 1;
  BaseSpec b; b.height = 5; b.face = F(FaceKind::curtain, "glass", Rgb{0.25, 0.24, 0.22}, Rgb{0.2, 0.24, 0.25}, 3, NA, NA, 5); s.base = b;
  s.tiers = {T(H - 1, F(FaceKind::bands, "terracotta", Rgb{0.74, 0.6, 0.44}, Rgb{0.16, 0.18, 0.18}, NA, 0.62, NA, 4.3))};
  s.roof = Rgb{0.45, 0.45, 0.44};
  tower(out, withHeight(fit, H - 1), s);
  lid(out, fit, H, 2.4, Rgb{0.84, 0.82, 0.78}, true);
}

inline void helenDiller(MeshBuilder& out, const Fit& fit) {  // :368
  const double H = (fit.height > 15 && fit.height < 45) ? fit.height : 28;
  TowerSpec s; s.height = H;
  BaseSpec b; b.height = 5.5; b.face = F(FaceKind::curtain, "glass", Rgb{0.22, 0.22, 0.22}, Rgb{0.16, 0.18, 0.2}, 3, NA, NA, 5.5); s.base = b;
  s.tiers = {Tc(H, F(FaceKind::bands, "metal", Rgb{0.74, 0.75, 0.75}, Rgb{0.34, 0.42, 0.46}, NA, 0.5, NA, 4.2), 0.6, 0.4, Rgb{0.8, 0.8, 0.8})};
  s.roof = Rgb{0.5, 0.5, 0.5};
  tower(out, withHeight(fit, H), s);
  const FrontWall f = frontWall(fit);
  for (double u = -f.L / 2 + 3; u < f.L / 2 - 2; u += 8) f.on(out, u, 2.75, 1.2, 0.8, 5.5, 0.8, Rgb{0.78, 0.77, 0.74}, surfaceTag("concrete"));
  f.on(out, 0, 5.9, 1.4, f.L - 1, 0.6, 1.4, Rgb{0.6, 0.61, 0.62}, surfaceTag("metal"));
}

inline void missionHall(MeshBuilder& out, const Fit& fit) {  // :387
  const double H = (fit.height > 15 && fit.height < 45) ? fit.height : 26;
  TowerSpec s; s.height = H - 3;
  BaseSpec b; b.height = 5; b.face = F(FaceKind::curtain, "glass", Rgb{0.3, 0.3, 0.3}, Rgb{0.2, 0.22, 0.24}, 3, NA, NA, 5); s.base = b;
  s.tiers = {T(H - 3, F(FaceKind::punched, "metal", Rgb{0.8, 0.8, 0.79}, Rgb{0.18, 0.2, 0.22}, 1.7, 0.6, NA, 3.9))};
  s.roof = Rgb{0.5, 0.5, 0.5};
  tower(out, withHeight(fit, H - 3), s);
  const Ring ring = towerRing(fit);
  double cx = 0, cz = 0;
  for (const P2& p : ring) { cx += p.x / ring.size(); cz += p.z / ring.size(); }
  Ring sm;
  for (const P2& p : ring) sm.push_back({cx + (p.x - cx) * 0.94, cz + (p.z - cz) * 0.94});
  TowerSpec s2; s2.height = 3;
  s2.tiers = {T(3, F(FaceKind::bands, "glass", Rgb{0.32, 0.33, 0.34}, Rgb{0.22, 0.26, 0.28}, NA, 0.3, NA, 3))};
  s2.roof = Rgb{0.45, 0.45, 0.45};
  Fit f2 = fit; f2.ring = sm; f2.height = 3;
  tower(out, f2, s2);
  const FrontWall f = frontWall(fit);
  const double u = f.L / 2 - 5, y0 = 5, y1 = H - 6;
  f.on(out, u, (y0 + y1) / 2, 0.3, 8, y1 - y0, 0.6, Rgb{0.18, 0.2, 0.23}, surfaceTag("glass"));
  for (double du : {-4.0, 4.0}) f.on(out, u + du, (y0 + y1) / 2, 0.5, 0.4, y1 - y0, 1.0, Rgb{0.62, 0.16, 0.12}, surfaceTag("metal"));
  for (double y : {y0, y1}) f.on(out, u, y, 0.5, 8.4, 0.4, 1.0, Rgb{0.62, 0.16, 0.12}, surfaceTag("metal"));
}

inline void rutterCenter(MeshBuilder& out, const Fit& fit) {  // :415
  const double H = 20;
  const Rgb RED{0.8, 0.36, 0.2};
  TowerSpec s; s.height = H;
  s.tiers = {T(H, F(FaceKind::punched, "stucco", RED, Rgb{0.12, 0.12, 0.14}, 6, 0.78, NA, 5))};
  s.roof = Rgb{0.55, 0.42, 0.36};
  tower(out, withHeight(fit, H), s);
  const double st = surfaceTag("stucco");
  const FrontWall f = frontWall(fit);
  const Rgb PURPLE{0.42, 0.22, 0.52};
  const double cu = -f.L * 0.15, cw = jsMin(16, f.L * 0.3);
  f.on(out, cu, H * 0.45, 0.1, cw, H * 0.9, 0.2, PURPLE, st);
  for (double s2 : {-1.0, 1.0}) f.on(out, cu + s2 * cw / 2, H * 0.45, 2, 0.6, H * 0.9, 4, PURPLE, st);
  f.on(out, cu, H * 0.92, 2, cw + 0.6, 0.6, 4, Rgb{0.95, 0.75, 0.2}, st);
  const double Tt = jsMax(36, jsMin(fit.height > 30 ? fit.height : 48, 50));
  const double tu = f.L / 2 - 4;
  f.on(out, tu, Tt / 2, -3, 7, Tt, 7, Rgb{0.86, 0.45, 0.18}, st);
  for (double y = H + 3; y < Tt - 6; y += 6) f.on(out, tu, y, 0.55, 0.6, 3.4, 0.2, Rgb{0.12, 0.12, 0.14}, 0);
  f.on(out, tu, Tt - 3, 0.6, 3.6, 3, 0.2, Rgb{0.95, 0.75, 0.2}, st);
}

inline void garage450South(MeshBuilder& out, const Fit& fit) {  // :445
  const double H = (fit.height > 12 && fit.height < 30) ? fit.height : 20;
  const Rgb WHITE2{0.9, 0.89, 0.85};
  TowerSpec s; s.height = H;
  s.tiers = {T(H, F(FaceKind::blank, "stucco", WHITE2, std::nullopt, NA, NA, NA, NA))};
  s.roof = Rgb{0.45, 0.45, 0.45};
  tower(out, withHeight(fit, H), s);
  const Ring ring = towerRing(fit);
  const Rgb dark{0.16, 0.16, 0.17};
  for (size_t i = 0; i < ring.size(); i++) {
    const P2 a = ring[i], b = ring[(i + 1) % ring.size()];
    const double L = std::hypot(b.x - a.x, b.z - a.z);
    if (L < 12) continue;
    const double tx = (b.x - a.x) / L, tz = (b.z - a.z) / L, nx = tz, nz = -tx;
    auto P = [&](double u, double y, double o) { return V3{a.x + tx * u + nx * o, y, a.z + tz * u + nz * o}; };
    for (int lv = 0; lv < std::floor(H / 2.9); lv++) {
      const double y0 = 1 + lv * 2.9, y1 = y0 + 1.9;
      for (double u = 1.5 + (lv % 3) * 1.4; u < L - 4; u += 4.6) {
        const double lean = (((long)(lv + std::floor(u + 0.5))) % 2 ? 1 : -1) * 0.9;
        out.quad({P(u, y0, 0.06), P(u + 2.6, y0, 0.06), P(u + 2.6 + lean, y1, 0.06), P(u + lean, y1, 0.06)}, V3{nx, 0, nz}, UVQ, dark, 0);
      }
    }
  }
  const FrontWall f = frontWall(fit);
  f.on(out, -f.L / 2 + 3, (H + 4) / 2, 2.5, 6, H + 4, 5, Rgb{0.6, 0.6, 0.58}, surfaceTag("concrete"));
  for (double y = 3; y < H + 2; y += 3) f.on(out, -f.L / 2 + 3, y, 5.06, 3.6, 0.3, 0.1, dark, 0);
}

inline void shed(MeshBuilder& out, const Fit& fit, const Rgb& CREAM) {  // :495
  const double H = (fit.height > 4 && fit.height < 14) ? fit.height : 8;
  TowerSpec s; s.height = H;
  s.tiers = {T(H, F(FaceKind::fins, "metal", CREAM, Rgb{0.74, 0.7, 0.55}, 0.35, 0.6, 0.04, H))};
  s.roof = Rgb{0.42, 0.42, 0.4};
  tower(out, withHeight(fit, H), s);
  const FrontWall f = frontWall(fit);
  const double metal = surfaceTag("metal");
  int k = 0;
  for (double u = -f.L / 2 + 6; u < f.L / 2 - 4; u += 14, k++) {
    if (k % 3 == 2) { f.on(out, u, 1.1, 0.06, 1.0, 2.2, 0.06, Rgb{0.68, 0.14, 0.12}, metal); f.on(out, u + 2.5, 2.4, 0.06, 1.0, 0.8, 0.06, Rgb{0.15, 0.17, 0.2}, 0); }
    else f.on(out, u, 2.2, 0.06, 4, 4.4, 0.08, Rgb{0.62, 0.62, 0.6}, metal);
  }
}
inline void pierShed(MeshBuilder& out, const Fit& fit) { shed(out, fit, Rgb{0.84, 0.79, 0.62}); }  // :481

// parts.ts:554
inline void stripRoof(MeshBuilder& out, const Ring& ring, double y, double rise, const Rgb& colour, const char* material) {
  const Ring inner = insetRing(ring, jsMax(0.5, jsMin(6, rise)));
  const double tag = surfaceTag(material);
  for (size_t i = 0; i < ring.size(); i++) {
    const size_t j = (i + 1) % ring.size();
    out.quad({V3{ring[i].x, y, ring[i].z}, V3{ring[j].x, y, ring[j].z}, V3{inner[j].x, y + rise, inner[j].z}, V3{inner[i].x, y + rise, inner[i].z}}, V3{0, 0.8, 0}, UVQ, colour, tag);
  }
  for (size_t i = 1; i + 1 < inner.size(); i++) {
    out.quad({V3{inner[0].x, y + rise, inner[0].z}, V3{inner[i].x, y + rise, inner[i].z}, V3{inner[i + 1].x, y + rise, inner[i + 1].z}, V3{inner[0].x, y + rise, inner[0].z}}, V3{0, 1, 0}, UVQ, colour, tag);
  }
}
inline void hooperShed(MeshBuilder& out, const Fit& fit) {  // :490
  shed(out, withHeight(fit, 9), Rgb{0.66, 0.67, 0.68});
  stripRoof(out, towerRing(fit), 9, 1.4, Rgb{0.55, 0.56, 0.57}, "metal");
}

inline void ucsfMissionBayHospital(MeshBuilder& out, const Fit& fit) {  // :518
  const Rgb WHITEH{0.9, 0.9, 0.88}, GLASSH{0.3, 0.44, 0.5};
  const double H = 31;
  TowerSpec s; s.height = H;
  BaseSpec b; b.height = 5; b.face = F(FaceKind::curtain, "glass", Rgb{0.75, 0.77, 0.77}, GLASSH, 2.4, 0.08, NA, 5); s.base = b;
  Tier t1 = T(H, F(FaceKind::curtain, "glass", Rgb{0.7, 0.72, 0.72}, GLASSH, 1.8, 0.06, NA, 4)); t1.inset = 1.5;
  s.tiers = {T(H - 4, F(FaceKind::bands, "metal", WHITEH, GLASSH, NA, 0.5, NA, 4.4)), t1};
  s.roof = Rgb{0.62, 0.62, 0.6};
  Crown cr; cr.kind = "flat"; s.crown = cr;
  tower(out, fit, s);
}
inline void ucsfMbCanopy(MeshBuilder& out) {  // :534
  const Rgb GREEN{0.38, 0.62, 0.22};
  box(out, 0, 5.3, 0, 4, 0.25, 11, Rgb{0.72, 0.73, 0.72}, surfaceTag("metal"));
  for (double z : {-9.0, -3.0, 3.0, 9.0}) box(out, -3.4, 2.6, z, 0.45, 2.6, 0.45, GREEN, surfaceTag("metal"));
}

inline bool has(const std::string& key) {
  static const char* const K[] = {"smithCardiovascular", "helenDiller", "missionHall", "rutterCenter", "garage450South", "pierShed", "hooperShed", "ucsfMissionBayHospital", "ucsfMbCanopy"};
  for (const char* k : K) if (key == k) return true;
  return false;
}
inline bool build(const std::string& key, MeshBuilder& out, const Fit& fit) {
  if (key == "smithCardiovascular") { smithCardiovascular(out, fit); return true; }
  if (key == "helenDiller") { helenDiller(out, fit); return true; }
  if (key == "missionHall") { missionHall(out, fit); return true; }
  if (key == "rutterCenter") { rutterCenter(out, fit); return true; }
  if (key == "garage450South") { garage450South(out, fit); return true; }
  if (key == "pierShed") { pierShed(out, fit); return true; }
  if (key == "hooperShed") { hooperShed(out, fit); return true; }
  if (key == "ucsfMissionBayHospital") { ucsfMissionBayHospital(out, fit); return true; }
  if (key == "ucsfMbCanopy") { ucsfMbCanopy(out); return true; }
  return false;
}

}  // namespace sf_mission_bay_c_ts
}  // namespace geo
