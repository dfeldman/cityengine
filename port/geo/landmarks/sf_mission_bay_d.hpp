// landmarks/sf/mission-bay.ts:548-705 — five88, mb360, thirdStreetGarage, owensGarage, owens1670Garage. Line-by-line. (agent sfB7)
#pragma once
#include "sf_mission_bay_a.hpp"

namespace geo {
namespace sf_mission_bay_d_ts {
using namespace sf_mission_bay_ts;

inline void five88(MeshBuilder& out, const Fit& fit) {  // :548
  const Rgb PLASTER{0.84, 0.84, 0.82}, CEDAR{0.6, 0.4, 0.24}, CORTEN{0.36, 0.19, 0.11}, ALU{0.92, 0.93, 0.93}, CONC{0.62, 0.61, 0.58};
  const double H = 16;
  TowerSpec s; s.height = H;
  BaseSpec b; b.height = 4.2; b.face = F(FaceKind::punched, "concrete", Rgb{0.7, 0.7, 0.68}, Rgb{0.2, 0.26, 0.3}, 4, 0.35, NA, 4.2); s.base = b;
  s.tiers = {Tc(H, F(FaceKind::punched, "stucco", PLASTER, Rgb{0.22, 0.26, 0.3}, 2.6, 0.55, NA, 2.95), 0.2, 0.3, Rgb{0, 0, 0})};
  s.tiers[0].cornice->colour = std::nullopt;
  s.roof = Rgb{0.5, 0.5, 0.5};
  Crown cr; cr.kind = "flat"; s.crown = cr;
  tower(out, fit, s);
  const Ring ring = towerRing(fit);
  double x0 = INFINITY, x1 = -INFINITY, z0 = INFINITY, z1 = -INFINITY;
  for (const P2& q : ring) { x0 = jsMin(x0, q.x); x1 = jsMax(x1, q.x); z0 = jsMin(z0, q.z); z1 = jsMax(z1, q.z); }
  const double metal = surfaceTag("metal");
  const double C = 20;
  box(out, x0 + C / 2 - 0.3, 4.2 + (H - 4.2) / 2 + 0.6, z0 + C / 2 - 0.3, C / 2, (H - 4.2) / 2 + 0.6, C / 2, CORTEN, metal);
  const double leans[6] = {0.9, -0.7, 1.1, -0.5, 0.6, -1.0};
  const double conc = surfaceTag("concrete");
  for (int k = 0; k < 6; k++) {
    const double t = 1.5 + k * 3.3, lean = leans[k];
    strut(out, V3{x0 + t, 0, z0 - 0.8}, V3{x0 + t + lean, 4.2, z0 - 0.8}, 0.4, 0.4, CONC, conc);
    strut(out, V3{x0 - 0.8, 0, z0 + t}, V3{x0 - 0.8, 4.2, z0 + t + lean}, 0.4, 0.4, CONC, conc);
  }
  box(out, x0 + 5.5, (H + 3) / 2, z1 - 5.5, 5.8, (H + 3) / 2, 5.8, ALU, metal);
  for (double y = 4; y < H + 2; y += 2.95) box(out, x0 + 5.5, y + 1.3, z1 - 5.5, 5.85, 0.7, 2.2, Rgb{0.24, 0.28, 0.32}, surfaceTag("glass"));
  for (double u = x0 + 16; u < x1 - 4; u += 9) box(out, u, 9.5, z1 + 0.12, 0.9, 5.2, 0.12, CEDAR, 0);
  for (double v = z0 + 6; v < z1 - 12; v += 9) box(out, x1 + 0.12, 9.5, v, 0.12, 5.2, 0.9, CEDAR, 0);
}

inline void mb360(MeshBuilder& out, const Fit& fit) {  // :586
  const double H = 20;
  TowerSpec s; s.height = H;
  BaseSpec b; b.height = 4.5; b.face = F(FaceKind::curtain, nullptr, Rgb{0.5, 0.52, 0.55}, Rgb{0.3, 0.38, 0.46}, 3, NA, NA, 4.5); s.base = b;
  s.tiers = {T(H, F(FaceKind::fins, "stucco", Rgb{0.9, 0.89, 0.86}, Rgb{0.34, 0.36, 0.62}, 1.9, 0.42, 0.45, 3.1))};
  s.roof = Rgb{0.5, 0.5, 0.5};
  Crown cr; cr.kind = "parapet"; cr.height = 1; cr.colour = Rgb{0.9, 0.89, 0.86}; s.crown = cr;
  tower(out, fit, s);
  const Ring ring = towerRing(fit);
  const EdgeAt e = edgeAt(ring, edgeFacing(ring));
  for (double u = -e.L / 2 + 6; u < e.L / 2 - 4; u += 8) {
    for (double y = 4.5; y < H - 1; y += 3.1) {
      const double x = e.mid.x + e.tx * u + e.nx * 0.8, z = e.mid.z + e.tz * u + e.nz * 0.8;
      boxAlong(out, x, y + 0.55, z, 2.4, 0.55, 0.8, e.heading, Rgb{0.22, 0.42, 0.72}, surfaceTag("glass"));
      boxAlong(out, x, y + 0.08, z, 2.5, 0.08, 0.85, e.heading, Rgb{0.85, 0.85, 0.83}, surfaceTag("concrete"));
    }
  }
}

inline void thirdStreetGarage(MeshBuilder& out, const Fit& fit) {  // :613
  TowerSpec s; s.height = 25;
  BaseSpec b; b.height = 4; b.face = F(FaceKind::punched, "stucco", Rgb{0.3, 0.42, 0.5}, Rgb{0.85, 0.6, 0.3}, 2.2, 0.5, NA, 4); s.base = b;
  s.tiers = {T(25, F(FaceKind::fins, "metal", Rgb{0.93, 0.93, 0.92}, Rgb{0.18, 0.18, 0.2}, 1.2, 0.55, 0.6, 3.5))};
  s.roof = Rgb{0.45, 0.45, 0.45};
  Crown cr; cr.kind = "flat"; s.crown = cr;
  tower(out, fit, s);
}

inline void owensGarage(MeshBuilder& out, const Fit& fit) {  // :628
  const double H = 29;
  const Rgb DARK{0.27, 0.22, 0.16};
  TowerSpec s; s.height = H;
  BaseSpec b; b.height = 3; b.face = F(FaceKind::blank, "stucco", Rgb{0.42, 0.4, 0.37}, std::nullopt, NA, NA, NA, NA); s.base = b;
  s.tiers = {T(H, F(FaceKind::fins, "metal", DARK, Rgb{0.1, 0.1, 0.1}, 1.6, 0.5, 0.3, 2.9))};
  s.roof = Rgb{0.4, 0.4, 0.4};
  Crown cr; cr.kind = "flat"; s.crown = cr;
  tower(out, withHeight(fit, H), s);
  const double metal = surfaceTag("metal");
  const Rgb TONES[3] = {Rgb{0.47, 0.38, 0.26}, Rgb{0.33, 0.27, 0.19}, Rgb{0.56, 0.47, 0.33}};
  const Ring ring = towerRing(fit);
  for (size_t i = 0; i < ring.size(); i++) {
    const EdgeAt e = edgeAt(ring, (int)i);
    if (e.L < 4) continue;
    for (int fl = 0; fl < 9; fl++) {
      const double y = 3 + fl * 2.9;
      if (y + 2.6 > H) break;
      double k = fl * 7 + (double)i * 31;
      for (double u = -e.L / 2 + 0.6 + (fl % 3) * 0.9; u < e.L / 2 - 1.2;) {
        k = (double)(toInt32(k * 1103515245.0 + 12345) & 0x7fffffff);
        const double w = 2.2 + std::fmod(k, 5) * 0.6;
        const double w2 = jsMin(w, e.L / 2 - 0.4 - u);
        if (std::fmod(k, 7) != 0) boxAlong(out, e.mid.x + e.tx * (u + w2 / 2) + e.nx * 0.4, y + 1.3, e.mid.z + e.tz * (u + w2 / 2) + e.nz * 0.4, (w2 - 0.15) / 2, 1.3, 0.04, e.heading, TONES[(long)std::fmod(k, 3)], metal);
        u += w;
      }
    }
  }
  const FrontWall f = frontWall(fit);
  const Rgb MURAL[3] = {Rgb{0.42, 0.44, 0.48}, Rgb{0.5, 0.42, 0.36}, Rgb{0.36, 0.4, 0.38}};
  int i = 0;
  for (double u = -f.L / 2 + 2; u < f.L / 2 - 2; u += 4, i++) f.on(out, u, 1.4, 0.2, 3.9, 2.8, 0.1, MURAL[i % 3], surfaceTag("stucco"));
}

inline void owens1670Garage(MeshBuilder& out, const Fit& fit) {  // :669
  const double H = 16;
  TowerSpec s; s.height = H;
  BaseSpec b; b.height = 1.2; b.face = F(FaceKind::blank, "concrete", Rgb{0.62, 0.6, 0.56}, std::nullopt, NA, NA, NA, NA); s.base = b;
  s.tiers = {T(H, F(FaceKind::fins, "metal", Rgb{0.36, 0.32, 0.27}, Rgb{0.3, 0.27, 0.23}, 4.5, 0.12, 0.25, 3.6))};
  s.roof = Rgb{0.45, 0.45, 0.45};
  Crown cr; cr.kind = "parapet"; cr.height = 1.1; cr.colour = Rgb{0.3, 0.29, 0.27}; cr.material = "metal"; s.crown = cr;
  tower(out, withHeight(fit, H), s);
  const Rgb STEEL{0.46, 0.44, 0.4};
  const double metal = surfaceTag("metal");
  const Ring ring = towerRing(fit);
  for (size_t i = 0; i < ring.size(); i++) {
    const EdgeAt e = edgeAt(ring, (int)i);
    if (e.L < 3) continue;
    auto at = [&](double u, double y, double w, double h) {
      boxAlong(out, e.mid.x + e.tx * u + e.nx * 0.3, y, e.mid.z + e.tz * u + e.nz * 0.3, w / 2, h / 2, 0.08, e.heading, STEEL, metal);
    };
    const double n = jsMax(1, std::round(e.L / 4.5));
    for (int k = 0; k <= n; k++) at(-e.L / 2 + (k * e.L) / n, (1.2 + H) / 2, 0.22, H - 1.2);
    for (double y = 1.2 + 3.6; y < H - 1; y += 3.6) at(0, y, e.L, 0.2);
  }
}

inline bool has(const std::string& key) {
  static const char* const K[] = {"five88", "mb360", "thirdStreetGarage", "owensGarage", "owens1670Garage"};
  for (const char* k : K) if (key == k) return true;
  return false;
}
inline bool build(const std::string& key, MeshBuilder& out, const Fit& fit) {
  if (key == "five88") { five88(out, fit); return true; }
  if (key == "mb360") { mb360(out, fit); return true; }
  if (key == "thirdStreetGarage") { thirdStreetGarage(out, fit); return true; }
  if (key == "owensGarage") { owensGarage(out, fit); return true; }
  if (key == "owens1670Garage") { owens1670Garage(out, fit); return true; }
  return false;
}

}  // namespace sf_mission_bay_d_ts
}  // namespace geo
