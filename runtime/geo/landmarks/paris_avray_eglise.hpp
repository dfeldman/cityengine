// paris/versailles/avray-eglise.ts — THE ÉGLISE SAINT-NICOLAS-ET-SAINT-MARC, VILLE-D'AVRAY, WHOLE FILE. Line-by-line; `// avray-eglise.ts:N` tags.
#pragma once
#include <algorithm>
#include <functional>
#include <optional>
#include <string>
#include <vector>
#include "church.hpp"
#include "fit.hpp"
#include "mesh_builder.hpp"
#include "paris_palaces_common.hpp"

namespace geo {

namespace avray_eglise_ts {  // avray-eglise.ts's file-local constants and helpers
// avray-eglise.ts:16 — the nave's share of the ring's long axis, and which end it is at
struct NaveSplit { double share; int end; };
inline const NaveSplit NAVE{0.62, 1};  // avray-eglise.ts:16
// avray-eglise.ts:17
struct WingLook { std::string stone, slate; double eaves, rise, inset; };
inline const WingLook WING{"#e2d6bd", "#5a5e60", 7, 2.6, 2};  // avray-eglise.ts:17

// avray-eglise.ts:20 — Sutherland–Hodgman: the part of ring r where k(p) ≥ 0, for k linear
inline Ring clip(const Ring& r, const std::function<double(const P2&)>& k) {
  Ring out;  // avray-eglise.ts:21
  for (size_t i = 0; i < r.size(); i++) {  // avray-eglise.ts:22
    const P2 a = r[i], b = r[(i + 1) % r.size()];  // avray-eglise.ts:23
    const double ka = k(a), kb = k(b);  // avray-eglise.ts:23
    if (ka >= 0) out.push_back(a);  // avray-eglise.ts:24
    if ((ka >= 0) != (kb >= 0)) {  // avray-eglise.ts:25
      const double t = ka / (ka - kb);  // avray-eglise.ts:25
      out.push_back(P2{a.x + (b.x - a.x) * t, a.z + (b.z - a.z) * t});  // avray-eglise.ts:25
    }
  }  // avray-eglise.ts:26
  return out;  // avray-eglise.ts:27
}  // avray-eglise.ts:28
}  // namespace avray_eglise_ts

// avray-eglise.ts:30 — export function avrayEglise(out, fit)
inline void avrayEglise(MeshBuilder& out, const Fit& fit) {
  using namespace avray_eglise_ts;
  // avray-eglise.ts:31
  const Ring ring = fit.ring && fit.ring->size() >= 3 ? *fit.ring
      : Ring{P2{-fit.hx, -fit.hz}, P2{fit.hx, -fit.hz}, P2{fit.hx, fit.hz}, P2{-fit.hx, fit.hz}};
  std::vector<double> xs, zs;  // avray-eglise.ts:33
  for (const P2& p : ring) { xs.push_back(p.x); zs.push_back(p.z); }  // avray-eglise.ts:33
  const double maxX = *std::max_element(xs.begin(), xs.end()), minX = *std::min_element(xs.begin(), xs.end());  // avray-eglise.ts:33
  const double maxZ = *std::max_element(zs.begin(), zs.end()), minZ = *std::min_element(zs.begin(), zs.end());  // avray-eglise.ts:33
  const bool alongX = maxX - minX >= maxZ - minZ;  // avray-eglise.ts:33
  const auto t = [&](const P2& p) -> double { return alongX ? p.x : p.z; };  // avray-eglise.ts:34
  double lo = t(ring[0]), hi = t(ring[0]);  // avray-eglise.ts:35
  for (const P2& p : ring) { lo = std::min(lo, t(p)); hi = std::max(hi, t(p)); }  // avray-eglise.ts:35
  const double cut = NAVE.end < 0 ? lo + (hi - lo) * NAVE.share : hi - (hi - lo) * NAVE.share;  // avray-eglise.ts:36
  const Ring nave = clip(ring, [&](const P2& p) -> double { return NAVE.end * (cut - t(p)); });  // avray-eglise.ts:37
  const Ring wing = clip(ring, [&](const P2& p) -> double { return NAVE.end * (t(p) - cut); });  // avray-eglise.ts:38

  // avray-eglise.ts:40 — the church on the nave's part of the ring (holes dropped)
  Fit naveFit = fit;  // avray-eglise.ts:40
  naveFit.ring = nave;  // avray-eglise.ts:40
  naveFit.holes = std::nullopt;  // avray-eglise.ts:40
  ChurchSpec spec;  // avray-eglise.ts:41
  spec.nave = Nave{5, 1, "gable", "low"};  // avray-eglise.ts:41
  spec.aisles = std::nullopt;  // avray-eglise.ts:42
  spec.transept = std::nullopt;  // avray-eglise.ts:42
  spec.chancel = Chancel{"apse"};  // avray-eglise.ts:42
  spec.tower = std::nullopt;  // avray-eglise.ts:42
  spec.front = Front{"pediment", "porch", "none", 3};  // avray-eglise.ts:43
  spec.walls = Walls{"limestone", "round", "none", std::nullopt, false};  // avray-eglise.ts:44
  church(out, naveFit, spec);  // avray-eglise.ts:40

  // avray-eglise.ts:47 — the wing's plain two-storey house on the rest of the ring
  if (wing.size() >= 3) {  // avray-eglise.ts:47
    palaces::ExtrudeOpts eo;  // avray-eglise.ts:48
    eo.eaves = WING.eaves;  // avray-eglise.ts:48
    eo.storeys = {palaces::Storey{0, 1.6, false, 0.9}, palaces::Storey{3.4, 1.5, false, 0.8}};  // avray-eglise.ts:48
    eo.bay = 3.4;  // avray-eglise.ts:48
    eo.win = 1.2;  // avray-eglise.ts:48
    eo.rise = WING.rise;  // avray-eglise.ts:48
    eo.inset = WING.inset;  // avray-eglise.ts:48
    eo.dormers = false;  // avray-eglise.ts:48
    palaces::extrude(out, std::vector<Ring>{wing}, palaces::palette(WING.stone, WING.slate), eo);  // avray-eglise.ts:48
  }  // avray-eglise.ts:49
}  // avray-eglise.ts:49

}  // namespace geo
