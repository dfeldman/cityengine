// paris/defense2/tourEria.ts — Tour Eria, whole file. Line-by-line; `// tourEria.ts:N` tags.
#pragma once
#include <algorithm>
#include <cmath>
#include <optional>
#include <vector>
#include "avatarkit/jsmath.hpp"
#include "jsnum.hpp"
#include "js_atrig.hpp"
#include "kit.hpp"
#include "models.hpp"
#include "paris_cb21.hpp"
#include "tower.hpp"

namespace geo {

namespace tour_eria_ts {  // tourEria.ts's file-local tunables and helpers
// tourEria.ts:17
constexpr double HEIGHT = 55;
// tourEria.ts:18
inline const char* GLASS = "#b4c8d8";
inline const char* FOLD = "#e6ecf0";
inline const char* CANOPY = "#f1f1ee";
inline const char* LOBBY_GLASS = "#5d6c78";
inline const char* ROOF = "#9a9c9e";
inline const char* GREEN = "#6f8f55";
// tourEria.ts:19
constexpr double LOBBY_H = 5.5, CANOPY_DEPTH = 3.5, CANOPY_T = 0.8, FLOOR = 4;
// tourEria.ts:20-22
constexpr double STEP = 2;        // m: ring resampling
constexpr double PINCH_W = 9;     // deg: half-width of the pinch between petals
constexpr double PINCH_EDGE = 12; // m from the straight back over which the pinch fades in
// tourEria.ts:24 — [from height m, pinch depth as a share of the radius]: the terraces step in between the petals
constexpr int PINCH_N = 3;
constexpr double PINCH_Y[PINCH_N] = {0, 35, 45};
constexpr double PINCH_D[PINCH_N] = {0.22, 0.34, 0.48};

// tourEria.ts:26 — resample: split each ring edge into pieces about `step` metres long
inline std::vector<P2> resample(const std::vector<P2>& r, double step) {
  std::vector<P2> o;
  for (size_t i = 0; i < r.size(); i++) {
    const P2 a = r[i], b = r[(i + 1) % r.size()];
    const double L = jsHypot({b.x - a.x, b.z - a.z});
    const double n = std::max(1.0, jsRound(L / step));
    for (int k = 0; k < static_cast<int>(n); k++) {
      o.push_back(P2{a.x + (b.x - a.x) * k / n, a.z + (b.z - a.z) * k / n});
    }
  }
  return o;
}
}  // namespace tour_eria_ts

// tourEria.ts:35 — tourEria: a fan of petal prisms pinched between terraces, on a canopied lobby
inline void tourEria(MeshBuilder& out, const Fit& fit) {
  const Ring r0 = towerRing(fit);  // tourEria.ts:36
  const double H = (fit.height > 40 && fit.height < 70) ? fit.height : tour_eria_ts::HEIGHT;
  // tourEria.ts:37-41 the straight back = the longest edge; the pivot is its middle, petals fan out to the far side
  size_t li = 0;
  double lL = 0;
  for (size_t i = 0; i < r0.size(); i++) {
    const P2 a = r0[i], b = r0[(i + 1) % r0.size()];
    const double L = jsHypot({b.x - a.x, b.z - a.z});
    if (L > lL) { lL = L; li = i; }
  }
  const P2 ea = r0[li], eb = r0[(li + 1) % r0.size()];
  const double ex = (eb.x - ea.x) / lL, ez = (eb.z - ea.z) / lL;
  const P2 piv{(ea.x + eb.x) / 2, (ea.z + eb.z) / 2};
  const std::vector<P2> ring = tour_eria_ts::resample(r0, tour_eria_ts::STEP);  // tourEria.ts:43
  double side = 0;  // tourEria.ts:45 side of the back the building lies on
  for (const P2& p : ring) side += (p.x - piv.x) * -ez + (p.z - piv.z) * ex;
  const double nx = -ez * jsSign(side), nz = ex * jsSign(side);  // tourEria.ts:46
  struct Info { double d, th; };
  std::vector<Info> info;  // tourEria.ts:47
  for (const P2& p : ring) {
    const double dx = p.x - piv.x, dz = p.z - piv.z;
    info.push_back(Info{dx * nx + dz * nz, jsAtan2(dx * nx + dz * nz, dx * ex + dz * ez) * 180 / 3.141592653589793});
  }
  std::vector<double> far_th;  // tourEria.ts:51
  for (const Info& q : info) if (q.d > tour_eria_ts::PINCH_EDGE) far_th.push_back(q.th);
  double t0 = std::numeric_limits<double>::infinity(), t1 = -std::numeric_limits<double>::infinity();  // tourEria.ts:52
  for (double th : far_th) { t0 = std::min(t0, th); t1 = std::max(t1, th); }
  const double joins[2] = {t0 + (t1 - t0) / 3, t0 + 2 * (t1 - t0) / 3};  // tourEria.ts:53
  // tourEria.ts:54 at(depth): the ring pulled in toward the pivot by depth * pinch, fading in toward the straight back
  auto at = [&](double depth) -> std::vector<P2> {
    std::vector<P2> r;
    for (size_t i = 0; i < ring.size(); i++) {
      const P2 p = ring[i];
      const double d = info[i].d, th = info[i].th;
      double s = 0;  // tourEria.ts:55 joins.reduce
      for (double j : joins) {
        const double q = (th - j) / tour_eria_ts::PINCH_W;
        s += avatarkit::fdlibm::exp(-(q * q));  // V8 Math.exp (fdlibm)
      }
      const double g = s * std::min(1.0, std::max(0.0, d / tour_eria_ts::PINCH_EDGE));  // tourEria.ts:58
      const double k = 1 - depth * g;  // tourEria.ts:59
      r.push_back(P2{piv.x + (p.x - piv.x) * k, piv.z + (p.z - piv.z) * k});
    }
    return r;
  };
  const Rgb glass = hex(tour_eria_ts::GLASS), fold = hex(tour_eria_ts::FOLD);  // tourEria.ts:60
  // lobby and canopy
  const std::vector<P2> base = at(tour_eria_ts::PINCH_D[0]);  // tourEria.ts:62
  cb21_ts::band(out, at(tour_eria_ts::PINCH_D[0] + 0.03), 0, tour_eria_ts::LOBBY_H, hex(tour_eria_ts::LOBBY_GLASS));  // tourEria.ts:63
  double cx = 0, cz = 0;  // tourEria.ts:64
  for (const P2& p : base) cx += p.x;
  for (const P2& p : base) cz += p.z;
  cx /= base.size();
  cz /= base.size();
  std::vector<P2> canopy;  // tourEria.ts:65
  for (const P2& p : base) {
    const double dx = p.x - cx, dz = p.z - cz;
    double L = jsHypot({dx, dz});
    if (L == 0) L = 1;  // Math.hypot(dx, dz) || 1
    canopy.push_back(P2{p.x + dx / L * tour_eria_ts::CANOPY_DEPTH, p.z + dz / L * tour_eria_ts::CANOPY_DEPTH});
  }
  cb21_ts::band(out, canopy, tour_eria_ts::LOBBY_H, tour_eria_ts::LOBBY_H + tour_eria_ts::CANOPY_T, hex(tour_eria_ts::CANOPY));  // tourEria.ts:66
  capPolygon(out, canopy, tour_eria_ts::LOBBY_H + tour_eria_ts::CANOPY_T, hex(tour_eria_ts::CANOPY), 0);  // tourEria.ts:67
  // petals: one prism per pinch step, a planted terrace on each step
  for (int s = 0; s < tour_eria_ts::PINCH_N; s++) {  // tourEria.ts:69
    const double y0 = std::max(tour_eria_ts::LOBBY_H + tour_eria_ts::CANOPY_T, tour_eria_ts::PINCH_Y[s]);
    const double y1 = s + 1 < tour_eria_ts::PINCH_N ? tour_eria_ts::PINCH_Y[s + 1] : H;
    const std::vector<P2> rr = at(tour_eria_ts::PINCH_D[s]);
    cb21_ts::PrismSkin skin{glass, fold, tour_eria_ts::FLOOR, 1.35, 0.3, std::nullopt, 0.06};  // tourEria.ts:73
    cb21_ts::prism(out, rr, y0, y1, skin);
    capPolygon(out, rr, y1, s + 1 < tour_eria_ts::PINCH_N ? hex(tour_eria_ts::GREEN) : hex(tour_eria_ts::ROOF), 0);  // tourEria.ts:74
  }
  cb21_ts::band(out, at(tour_eria_ts::PINCH_D[tour_eria_ts::PINCH_N - 1]), H, H + 1.2, fold);  // tourEria.ts:75
}

}  // namespace geo
