// lmT12b f: paris/louvre-basins.ts (louvrePyramidBasins; out.water pools go to MeshBuilder.water), paris/montmartre/dalida-bust.ts (dalidaBust).
#pragma once
#include <algorithm>
#include <array>
#include <cmath>
#include <vector>
#include "kit.hpp"
#include "fit.hpp"
#include "models.hpp"
#include "../projection.hpp"
#include "../jsnum.hpp"
#include "../js_trig.hpp"

namespace geo {
namespace louvre_basins_ts {
using Poly = std::vector<std::array<double, 2>>;
constexpr double BASINS_LAT = 48.860963, BASINS_LON = 2.335911, KERB_TOP = 0.14, KERB_W = 0.3, WATER_Y = 0.11;
inline const Rgb STONE{0.24, 0.25, 0.26};
inline const std::vector<Poly>& RINGS() {
  static const std::vector<Poly> R = {
    {{48.8608145, 2.33519}, {48.8606988, 2.3356525}, {48.8607676, 2.3356003}, {48.860907, 2.3354996}},
    {{48.8606881, 2.3356983}, {48.8605755, 2.3361517}, {48.8608302, 2.3362974}, {48.8608706, 2.3363223}},
    {{48.8613244, 2.3360581}, {48.8609126, 2.3363465}, {48.8610082, 2.3363981}, {48.861207, 2.3365143}},
    {{48.8614527, 2.33556}, {48.8612459, 2.3356925}, {48.8613362, 2.3360124}},
    {{48.861225, 2.3357048}, {48.8611066, 2.3361775}, {48.8612566, 2.3360691}, {48.8613158, 2.3360268}},
    {{48.8608014, 2.3359996}, {48.8608957, 2.3363178}, {48.8611066, 2.3361775}},
    {{48.8609153, 2.3355315}, {48.8608494, 2.3355795}, {48.8608049, 2.3356125}, {48.8607399, 2.3356601}, {48.860708, 2.3356835}, {48.8607712, 2.3358979}, {48.8608014, 2.3359996}},
  };
  return R;
}
inline Poly metres(const Poly& ring) {  // louvre-basins.ts:29
  const double kx = lonScale(BASINS_LAT), kz = latScale();
  Poly o;
  for (const auto& p : ring) o.push_back({(p[1] - BASINS_LON) * kx, (p[0] - BASINS_LAT) * kz});
  return o;
}
inline Poly inset(const Poly& poly, double d) {  // louvre-basins.ts:38
  double area = 0;
  for (size_t i = 0, j = poly.size() - 1; i < poly.size(); j = i++) area += poly[j][0] * poly[i][1] - poly[i][0] * poly[j][1];
  const double sgn = area > 0 ? 1 : -1;
  const size_t n = poly.size();
  struct L { double px, pz, dx, dz; };
  std::vector<L> lines;
  for (size_t i = 0; i < n; i++) {
    const auto& p = poly[i]; const auto& q = poly[(i + 1) % n];
    const double dx = q[0] - p[0], dz = q[1] - p[1];
    double l = jsHypot({dx, dz}); if (l == 0) l = 1;
    const double nx = (-dz / l) * sgn, nz = (dx / l) * sgn;
    lines.push_back({p[0] + nx * d, p[1] + nz * d, dx, dz});
  }
  Poly out;
  for (size_t i = 0; i < n; i++) {
    const L& A = lines[(i + n - 1) % n]; const L& B = lines[i];
    const double den = A.dx * B.dz - A.dz * B.dx;
    if (std::abs(den) < 1e-9) { out.push_back({B.px, B.pz}); continue; }
    const double t = ((B.px - A.px) * B.dz - (B.pz - A.pz) * B.dx) / den;
    out.push_back({A.px + A.dx * t, A.pz + A.dz * t});
  }
  return out;
}
inline Poly clean(const Poly& poly) {  // louvre-basins.ts:57
  Poly o;
  for (size_t i = 0; i < poly.size(); i++) { const auto& q = poly[(i + 1) % poly.size()]; if (jsHypot({poly[i][0] - q[0], poly[i][1] - q[1]}) > 0.05) o.push_back(poly[i]); }
  return o;
}
}  // namespace louvre_basins_ts

inline void louvrePyramidBasins(MeshBuilder& out, const Fit&) {  // louvre-basins.ts:64
  using namespace louvre_basins_ts;
  for (const auto& raw : RINGS()) {
    const Poly o = clean(metres(raw)), i = inset(o, KERB_W);
    const size_t n = o.size();
    for (size_t k = 0; k < n; k++) {
      const auto& a = o[k]; const auto& b = o[(k + 1) % n]; const auto& c = i[k]; const auto& d = i[(k + 1) % n];
      const double ex = b[0] - a[0], ez = b[1] - a[1];
      double l = jsHypot({ex, ez}); if (l == 0) l = 1;
      const double mx = (c[0] + d[0]) / 2 - (a[0] + b[0]) / 2, mz = (c[1] + d[1]) / 2 - (a[1] + b[1]) / 2;
      const double s = (-ez * mx + ex * mz) > 0 ? -1 : 1;
      const double nx = (-ez / l) * s, nz = (ex / l) * s;
      out.quad({{V3{a[0], -0.05, a[1]}, V3{b[0], -0.05, b[1]}, V3{b[0], KERB_TOP, b[1]}, V3{a[0], KERB_TOP, a[1]}}}, V3{nx, 0, nz}, UVQ, STONE, 0);
      out.quad({{V3{a[0], KERB_TOP, a[1]}, V3{b[0], KERB_TOP, b[1]}, V3{d[0], KERB_TOP, d[1]}, V3{c[0], KERB_TOP, c[1]}}}, V3{0, 1, 0}, UVQ, shade(STONE, 1.15), 0);
      out.quad({{V3{c[0], -0.05, c[1]}, V3{d[0], -0.05, d[1]}, V3{d[0], KERB_TOP, d[1]}, V3{c[0], KERB_TOP, c[1]}}}, V3{-nx, 0, -nz}, UVQ, STONE, 0);
    }
    {  // louvre-basins.ts:90 the pool
      std::vector<P2> wr; for (const auto& q : i) wr.push_back({q[0], q[1]});
      out.water.push_back(water::poolF(wr, WATER_Y));
    }
  }
}

inline void dalidaBust(MeshBuilder& out, const Fit&) {  // dalida-bust.ts:34
  constexpr double PLINTH_HW = 0.4, PLINTH_HZ = 0.35, PLINTH_H = 1.6, BASE_HW = 0.5, BASE_HZ = 0.45, BASE_H = 0.25, CAP_H = 0.1, CAP_PROUD = 0.06;
  constexpr double SHOULDER_HW = 0.27, SHOULDER_HZ = 0.13, SHOULDER_H = 0.12, CHEST_H = 0.3, CHEST_HW = 0.2, NECK_R = 0.05, NECK_H = 0.14;
  constexpr double HEAD_R = 0.1, HEAD_H = 0.24, HAIR_R = 0.125, HAIR_DROP = 0.3;
  const Rgb BRONZE{0.22, 0.15, 0.09}, GOLD{0.72, 0.55, 0.22}, HAIR{0.15, 0.1, 0.06}, STONE{0.78, 0.74, 0.65};
  const double ash = surfaceTag("ashlar");
  box(out, 0, BASE_H / 2, 0, BASE_HW, BASE_H / 2, BASE_HZ, STONE, ash);
  box(out, 0, BASE_H + (PLINTH_H - BASE_H - CAP_H) / 2, 0, PLINTH_HW, (PLINTH_H - BASE_H - CAP_H) / 2, PLINTH_HZ, STONE, ash);
  box(out, 0, PLINTH_H - CAP_H / 2, 0, PLINTH_HW + CAP_PROUD, CAP_H / 2, PLINTH_HZ + CAP_PROUD, STONE, ash);
  const double y0 = PLINTH_H;
  box(out, 0, y0 + SHOULDER_H / 2, 0, SHOULDER_HW, SHOULDER_H / 2, SHOULDER_HZ, BRONZE, FIXED);
  prism(out, 0, 0, y0 + SHOULDER_H, y0 + SHOULDER_H + CHEST_H, SHOULDER_HW * 0.9, 8, GOLD, FIXED, CHEST_HW * 0.6);
  const double yn = y0 + SHOULDER_H + CHEST_H * 0.9;
  prism(out, 0, 0.01, yn, yn + NECK_H, NECK_R, 8, BRONZE, FIXED);
  const double yh = yn + NECK_H * 0.8;
  prism(out, 0, -0.01, yh, yh + HEAD_H, HEAD_R, 10, BRONZE, FIXED, HEAD_R * 0.8);
  box(out, 0, yh + HEAD_H * 0.45, -HEAD_R - 0.01, 0.014, 0.03, 0.02, BRONZE, FIXED);
  prism(out, 0, 0.025, yh + HEAD_H * 0.35, yh + HEAD_H + 0.02, HAIR_R, 10, HAIR, FIXED, HAIR_R * 0.7);
  box(out, 0, yh + HEAD_H * 0.35 - HAIR_DROP / 2 + 0.04, 0.09, HAIR_R * 0.95, HAIR_DROP / 2, 0.045, HAIR, FIXED);
  for (int s : {-1, 1}) box(out, s * (HEAD_R + 0.02), yh + HEAD_H * 0.25, 0.0, 0.03, HEAD_H * 0.3, HEAD_R * 0.8, HAIR, FIXED);
}
}  // namespace geo
