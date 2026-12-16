// landmarks/sf/coit-tower.ts — Coit Tower. Line-by-line; `// coit-tower.ts:N`. Builder: box, quad (no kit calls).
#pragma once
#include "kit.hpp"

namespace geo {
namespace coit {
constexpr Rgb CONCRETE{0.6, 0.6, 0.58}, SHADE{0.5, 0.5, 0.48}, DARK{0.3, 0.3, 0.32}, NICHE{0.56, 0.53, 0.49};
constexpr double H = 64, R0 = 5.8, R1 = 5.2;

inline double r(double y) { return R0 + (R1 - R0) * (y / H); }  // coit-tower.ts:30

// :33 A ring of n faces between y0 and y1; each odd face `flute` further in.
inline void shaft(MeshBuilder& out, double y0, double y1, int n, double flute, const Rgb& c, const Rgb& c2) {
  for (int i = 0; i < n; i++) {
    const double a0 = ((double)i / n) * M_PI * 2;
    const double a1 = ((double)(i + 1) / n) * M_PI * 2;
    const double am = (a0 + a1) / 2;
    const double k = i % 2 ? flute : 0;
    auto P = [&](double a, double y) -> V3 { return {std::sin(a) * (r(y) - k), y, std::cos(a) * (r(y) - k)}; };
    out.quad({{P(a0, y0), P(a1, y0), P(a1, y1), P(a0, y1)}}, {std::sin(am), 0.02, std::cos(am)}, UVQ, i % 2 ? c2 : c, 0);
    if (k > 0) {
      for (double a : {a0, a1}) {
        auto o = [&](double y) -> V3 { return {std::sin(a) * r(y), y, std::cos(a) * r(y)}; };
        out.quad({{o(y0), P(a, y0), P(a, y1), o(y1)}}, {std::cos(a), 0, -std::sin(a)}, UVQ, SHADE, 0);
      }
    }
  }
}

// :52 An arched opening on face a, centred at height y, w wide and h tall.
inline void arch(MeshBuilder& out, double a, double y, double w, double h, const Rgb& colour = DARK) {
  const double rr = r(y) + 0.02;
  const double cx = std::sin(a) * rr, cz = std::cos(a) * rr;
  const double tx = std::cos(a), tz = -std::sin(a);
  auto P = [&](double u, double v) -> V3 { return {cx + tx * u, y + v, cz + tz * u}; };
  const int n = 6;
  out.quad({{P(-w / 2, -h / 2), P(w / 2, -h / 2), P(w / 2, h / 2 - w / 2), P(-w / 2, h / 2 - w / 2)}}, {std::sin(a), 0, std::cos(a)}, UVQ, colour, 0);
  for (int i = 0; i < n; i++) {
    const double t0 = M_PI - ((double)i / n) * M_PI;
    const double t1 = M_PI - ((double)(i + 1) / n) * M_PI;
    const double c = h / 2 - w / 2;
    out.quad({{P(0, c), P((std::cos(t0) * w) / 2, c + (std::sin(t0) * w) / 2), P((std::cos(t1) * w) / 2, c + (std::sin(t1) * w) / 2), P(0, c)}},
             {std::sin(a), 0, std::cos(a)}, UVQ, colour, 0);
  }
}
}  // namespace coit

// :71 coitTower(out, fit?)
inline void coitTower(MeshBuilder& out, const Fit* fit = nullptr) {
  using namespace coit;
  const double fx = std::min(16.0, std::max(11.0, fit ? fit->hx : 14.0));
  const double fz = std::min(14.0, std::max(10.0, fit ? fit->hz : 12.0));
  box(out, 0, 4.5, 0, fx, 4.5, fz, CONCRETE, 0);
  box(out, 0, 9.3, 0, fx + 0.3, 0.3, fz + 0.3, SHADE, 0);
  box(out, 0, 3, -fz - 0.6, 3, 3, 0.6, SHADE, 0);
  box(out, 0, 2.4, -fz - 1.25, 1.4, 2.4, 0.05, DARK, 0);
  shaft(out, 9, 48, 16, 0.35, CONCRETE, {0.66, 0.65, 0.62});
  shaft(out, 48, 58, 8, 0, CONCRETE, CONCRETE);
  for (int i = 0; i < 8; i++) {
    const double a = ((i + 0.5) / 8) * M_PI * 2;
    arch(out, a, 53, 2.6, 8.4, NICHE);
    const double rr = r(49.2);
    box(out, std::sin(a) * (rr + 0.25), 49.6, std::cos(a) * (rr + 0.25), 1.5, 0.45, 0.2, SHADE, 0);
    for (double u : {-1.0, 0.0, 1.0}) {
      const double b = a + u * 0.14;
      arch(out, b, 59.8, 0.55, 1.3);
    }
  }
  shaft(out, 58, H - 0.8, 8, 0, CONCRETE, CONCRETE);
  for (int i = 0; i < 8; i++) arch(out, ((double)i / 8) * M_PI * 2, 61.4, 1.6, 2.6);
  shaft(out, H - 0.8, H, 16, 0, SHADE, SHADE);
  const int n = 16;
  for (int i = 0; i < n; i++) {
    const double a0 = ((double)i / n) * M_PI * 2;
    const double a1 = ((double)(i + 1) / n) * M_PI * 2;
    out.quad({{{std::sin(a0) * r(H), H, std::cos(a0) * r(H)}, {std::sin(a1) * r(H), H, std::cos(a1) * r(H)}, {0, H, 0}, {0, H, 0}}}, {0, 1, 0}, UVQ, SHADE, 0);
  }
}

}  // namespace geo
