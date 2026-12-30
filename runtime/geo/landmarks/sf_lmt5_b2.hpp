// lmT5b batch 2: sf/aquatic-bleachers.ts (aquaticBleachers). `// aquatic-bleachers.ts:N`.
#pragma once
#include <cmath>
#include <string>
#include "kit.hpp"
#include "fit.hpp"

namespace geo {
namespace sf_lmt5_b2_ts {

// ---- aquatic-bleachers.ts
namespace aq {
constexpr Rgb CONCRETE{0.5, 0.495, 0.48};  // :9
constexpr Rgb TREAD{0.56, 0.555, 0.54};
constexpr Rgb RAIL{0.6, 0.63, 0.66};
constexpr double Ux = 0.834, Uz = 0.552;
constexpr double Bx = 0.552, Bz = -0.834;
}  // namespace aq

// aquatic-bleachers.ts:20
inline void aquaticBleachers(MeshBuilder& out, const Fit& fit) {
  using namespace aq;
  const double HEADING = jsAtan2(-Uz, Ux);
  auto g = [&](double x, double z) -> double { return fit.groundAt ? fit.groundAt(x, z) : 0.0; };
  const double T = 1.25, R = 0.45, N = 14, WALK = 3;
  const double metal = surfaceTag("metal");
  const double conc = surfaceTag("concrete");
  struct XZ { double x, z; };
  auto at = [&](double s, double d) -> XZ { return {Ux * s + Bx * d, Uz * s + Bz * d}; };
  auto slab = [&](double s0, double s1, double d0, double d1, double y0, double y1, const Rgb& c, double tag) {
    const XZ m = at((s0 + s1) / 2, (d0 + d1) / 2);
    boxAlong(out, m.x, (y0 + y1) / 2, m.z, (s1 - s0) / 2, (y1 - y0) / 2, (d1 - d0) / 2, HEADING, c, tag);
  };
  auto rail = [&](const XZ& a, const XZ& b, double y0, double y1) {
    for (const double h : {0.5, 1.0}) strut(out, {a.x, y0 + h, a.z}, {b.x, y1 + h, b.z}, 0.05, 0.05, RAIL, metal, false);
    const double L = std::hypot(b.x - a.x, b.z - a.z);
    for (double t = 0; t <= L; t += 2.5) {
      const double f = t / L;
      strut(out, {a.x + (b.x - a.x) * f, y0 + (y1 - y0) * f, a.z + (b.z - a.z) * f}, {a.x + (b.x - a.x) * f, y0 + (y1 - y0) * f + 1.02, a.z + (b.z - a.z) * f}, 0.05, 0.05, RAIL, metal, false);
    }
  };
  const double spans[2][2] = {{-40.5, -3.8}, {-2.3, 40.5}};
  for (const auto& sp : spans) {
    const double s0 = sp[0], s1 = sp[1];
    const XZ foot = at((s0 + s1) / 2, 0);
    const double base = g(foot.x, foot.z);
    const double top = base + N * R;
    for (int i = 0; i < N; i++) slab(s0, s1, i * T, (i + 1) * T, base - 1, base + (i + 1) * R, i % 2 ? CONCRETE : TREAD, conc);
    slab(s0, s1, N * T, N * T + WALK, base - 1, top, CONCRETE, conc);  // :43
    for (double s = s0 + 2; s <= s1 - 2; s += 6) slab(s - 0.35, s + 0.35, N * T + WALK, N * T + WALK + 0.35, base - 1, top - 0.1, Rgb{0.46, 0.455, 0.44}, conc);
    for (const double sc : {s0 + 2.5, (s0 + s1) / 2, s1 - 2.5}) {  // :46
      for (int i = 0; i < N; i++) for (const double half : {0.0, 0.5}) {
        slab(sc - 0.9, sc + 0.9, (i + half) * T, (i + half + 0.5) * T, base + i * R, base + i * R + (half != 0 ? R / 2 : 0) + 0.22, Rgb{0.62, 0.615, 0.6}, conc);
      }
      for (const double side : {-1.05, 1.05}) rail(at(sc + side, 0), at(sc + side, N * T), base + 0.45, top + 0.45);
    }
    const Rgb WHITE{0.8, 0.79, 0.76};  // :57
    const double D = N * T + WALK;
    const double ends[2][2] = {{s0, -1}, {s1, 1}};
    for (const auto& en : ends) {
      const double se = en[0], out_ = en[1];
      for (const double off : {0.0, 0.3}) {
        const double sx = se + out_ * off;
        auto P = [&](double d, double y) -> V3 { const XZ q = at(sx, d); return {q.x, y, q.z}; };
        const V3 n = {Ux * out_ * (off != 0 ? 1 : -1), 0, Uz * out_ * (off != 0 ? 1 : -1)};
        const std::array<V2, 4> UVW = {{{0, 0}, {0, 1}, {1, 1}, {1, 0}}};
        out.quad({{P(0, base - 1), P(0, base + 0.6), P(N * T, top + 0.6), P(N * T, base - 1)}}, n, UVW, WHITE, conc);
        out.quad({{P(N * T, base - 1), P(N * T, top + 0.6), P(D, top + 0.6), P(D, base - 1)}}, n, UVW, WHITE, conc);
      }
      const XZ c0 = at(se + out_ * 0.15, 0), c1 = at(se + out_ * 0.15, N * T), c2 = at(se + out_ * 0.15, D);  // :70
      strut(out, {c0.x, base + 0.6, c0.z}, {c1.x, top + 0.6, c1.z}, 0.34, 0.06, WHITE, conc, false);
      strut(out, {c1.x, top + 0.6, c1.z}, {c2.x, top + 0.6, c2.z}, 0.34, 0.06, WHITE, conc, false);
      rail(c0, c1, base + 0.6, top + 0.6);
      if (s1 > 0 && out_ > 0) {
        const XZ dq = at(se + 0.32, N * T - 2);
        boxAlong(out, dq.x, base + 1.3, dq.z, 0.04, 1.3, 1.5, HEADING, Rgb{0.6, 0.6, 0.6}, metal);
        const XZ sq = at(se + 0.32, N * T - 4.4);
        boxAlong(out, sq.x, base + 1.05, sq.z, 0.04, 1.05, 0.5, HEADING, Rgb{0.55, 0.56, 0.55}, metal);
      }
    }
    rail(at(s0, N * T), at(s1, N * T), top, top);  // :84
    rail(at(s0, N * T + WALK - 0.1), at(s1, N * T + WALK - 0.1), top, top);
  }
  const XZ pm = at(0, -2);
  const double pb = g(pm.x, pm.z);
  boxAlong(out, pm.x, pb - 0.4, pm.z, 42, 0.45, 2, HEADING, Rgb{0.56, 0.555, 0.54}, conc);
}

inline bool build(const std::string& k, MeshBuilder& out, const Fit& f) {
  if (k == "aquaticBleachers") aquaticBleachers(out, f);
  else return false;
  return true;
}
inline bool has(const std::string& k) { return k == "aquaticBleachers"; }

}  // namespace sf_lmt5_b2_ts
}  // namespace geo
