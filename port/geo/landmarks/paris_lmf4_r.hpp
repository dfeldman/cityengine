// lmF4 (r): paris/museums/hopital-saint-louis.ts. Line-by-line; `// hopital-saint-louis.ts:N`.
#pragma once
#include <array>
#include <cmath>
#include <vector>
#include "jsnum.hpp"
#include "kit.hpp"
#include "fit.hpp"
#include "paris_palaces_common.hpp"
#include "paris_lmf4_civic.hpp"

namespace geo {
namespace lmf4 {
namespace hsl_ts {
using palaces::Pal;
using lmf4::mcivic_ts::stack;
constexpr double HX = 60.35;  // :8
constexpr double HZ = 64.4;

// hopital-saint-louis.ts:60
inline void rangeSide(MeshBuilder& out, const Pal& p, const Rgb& brick, double x0, double x1, double zo, double zq, double E) {
  block(out, x0, x1, zo, zq, 0, E, brick);
  block(out, x0, x1, zo - 0.08, zq + 0.08, 0, 0.8, shade(p.stone, 0.86));
  block(out, x0, x1, zo - 0.2, zq + 0.2, E - 0.55, E, p.trim);
  block(out, x0, x1, zo - 0.08, zq + 0.08, 4.7, 5.0, p.trim);
  const double bay = 4.7;
  const double n = jsRound((x1 - x0) / bay);
  const double step = (x1 - x0) / n;
  const Face fs[2] = {Face::mz, Face::pz};
  const double zs[2] = {zo, zq};
  for (int k = 0; k < 2; k++) {
    const Face f = fs[k];
    const double z = zs[k];
    for (int i = 0; i < (int)n; i++) {
      const double t = x0 + (i + 0.5) * step;
      if (std::fabs(t) < 6.5) continue;
      const double yy[2][2] = {{1.5, 4.1}, {5.6, 8.8}};
      for (const auto& y01 : yy) {
        const double y0 = y01[0], y1 = y01[1];
        palaces::rectOn(out, f, z, t - 1.15, t + 1.15, y0 - 0.2, y1 + 0.3, p.stone, 0.05);
        palaces::rectOn(out, f, z, t - 0.85, t + 0.85, y0, y1, p.glass, 0.09);
        palaces::rectOn(out, f, z, t - 0.05, t + 0.05, y0, y1, p.stone, 0.11);
      }
      palaces::rectOn(out, f, z, t - 1.3, t + 1.3, 5.6 - 0.32, 5.6 - 0.2, p.trim, 0.09);
    }
  }
  const double rise = 8.5;
  const double d = (zq - zo) / 2;
  roof(out, x0 - 0.3, x1 + 0.3, zo - 0.3, zq + 0.3, E, rise, 0.01, d + 0.29, p.slate);
  for (int k = 0; k < 2; k++) {
    palaces::DormOpts dopt;
    dopt.w = 1.3; dopt.h = 2.4; dopt.set = 0.15;
    palaces::dormers(out, fs[k], zs[k], x0 + 1, -6, E + 0.3, 9.4, p, dopt);
    palaces::dormers(out, fs[k], zs[k], 6, x1 - 1, E + 0.3, 9.4, p, dopt);
  }
  const double m = (zo + zq) / 2;
  for (const double x : {-32.0, -14.0, 14.0, 32.0}) stack(out, x, m, E + rise - 2, E + rise + 1.4, 0.55, 1.1, brick, shade(p.dark, 1.5));
}

// hopital-saint-louis.ts:97
inline void pavilion(MeshBuilder& out, const Pal& p, const Rgb& brick, double x0, double x1, double z0, double z1, double E, double rise) {
  block(out, x0, x1, z0, z1, 0, E, brick);
  block(out, x0 - 0.1, x1 + 0.1, z0 - 0.1, z1 + 0.1, 0, 0.8, shade(p.stone, 0.86));
  block(out, x0 - 0.1, x1 + 0.1, z0 - 0.1, z1 + 0.1, 4.7, 5.0, p.trim);
  block(out, x0 - 0.1, x1 + 0.1, z0 - 0.1, z1 + 0.1, 9.2, 9.5, p.trim);
  block(out, x0 - 0.3, x1 + 0.3, z0 - 0.3, z1 + 0.3, E - 0.55, E, p.trim);
  for (const double x : {x0, x1}) {
    for (const double z : {z0, z1}) {
      for (double y = 0.9; y < E - 0.8; y += 1.3) block(out, x - 0.75, x + 0.75, z - 0.75, z + 0.75, y, y + 0.65, p.stone);
    }
  }
  const double cx = (x0 + x1) / 2;
  const double cz = (z0 + z1) / 2;
  const double hw = (x1 - x0) * 0.26;
  struct FPC { Face f; double pl, ct; };
  const FPC fpc[4] = {{Face::mz, z0, cx}, {Face::pz, z1, cx}, {Face::mx, x0, cz}, {Face::px, x1, cz}};
  for (const FPC& e : fpc) {
    for (const double s : {-1.0, 1.0}) {
      const double yy[3][2] = {{1.5, 4.1}, {5.6, 8.6}, {10, 12.4}};
      for (const auto& y01 : yy) {
        const double y0 = y01[0], y1 = y01[1];
        palaces::rectOn(out, e.f, e.pl, e.ct + s * hw - 1.05, e.ct + s * hw + 1.05, y0 - 0.18, y1 + 0.25, p.stone, 0.05);
        palaces::rectOn(out, e.f, e.pl, e.ct + s * hw - 0.75, e.ct + s * hw + 0.75, y0, y1, p.glass, 0.09);
      }
    }
    palaces::slabOn(out, e.f, e.pl, e.ct - 2.6, e.ct + 2.6, E - 0.55, E, 0.02, p.trim);
  }
  const double w = std::min(x1 - x0, z1 - z0);
  roof(out, x0 - 0.35, x1 + 0.35, z0 - 0.35, z1 + 0.35, E, rise, (x1 - x0) / 2 - w * 0.09 + 0.35, (z1 - z0) / 2 - w * 0.09 + 0.35, p.slate);
  block(out, cx - w * 0.09 - 0.04, cx + w * 0.09 + 0.04, cz - w * 0.09 - 0.04, cz + w * 0.09 + 0.04, E + rise, E + rise + 0.3, p.lead);
  block(out, cx - 0.06, cx + 0.06, cz - 0.06, cz + 0.06, E + rise + 0.3, E + rise + 1.5, p.lead);
  for (const double s : {-1.0, 1.0}) stack(out, cx + s * (x1 - x0) * 0.22, cz, E + 3, E + rise - 0.9, 0.55, 1.2, brick, shade(p.dark, 1.5));
}

// hopital-saint-louis.ts:15
inline void draw(MeshBuilder& out) {
  const Pal p = palaces::palette("#dcd2bd", "#454b51");
  const Rgb brick = hex("#a65c45");
  const double E = 10;
  auto range = [&](double hx, double angle, double tx, double tz) {
    MeshBuilder q;
    rangeSide(q, p, brick, -hx, hx, -4.6, 4.6, E);
    placed(out, q, angle, tx, tz);
  };
  range(49, 0, 0, -49.9);
  range(49, M_PI, 0, 57.85);
  range(49.2, M_PI / 2, -53.6, 4);
  range(49.2, -M_PI / 2, 53.6, 4);
  const double ab[2][2] = {{-60.2, -48.8}, {48.8, 60.2}};
  for (const auto& q : ab) {
    const double a = q[0], b = q[1];
    pavilion(out, p, brick, a, b, a < 0 ? -64.4 : -56.4, -45.2, 13.5, 10);
    pavilion(out, p, brick, a, b, 53.3, 64.4, 13.5, 10);
  }
  pavilion(out, p, brick, -4.8, 4.8, -56.3, -40.5, 13.5, 10);
  pavilion(out, p, brick, -4.8, 4.8, 51.3, 64.3, 13.5, 10);
  pavilion(out, p, brick, -60.2, -47, -0.5, 8.7, 13.5, 10);
  pavilion(out, p, brick, 47, 60.2, -0.5, 8.7, 13.5, 10);
  palaces::rectOn(out, Face::mz, -56.3, -2.7, 2.7, 0.2, 7.2, p.stone, 0.1);
  palaces::archOn(out, Face::mz, -56.3, 0, 0, 3.8, 6.2, p.dark, 0.14);
  palaces::archOn(out, Face::pz, -40.5, 0, 0, 3.8, 6.2, p.dark, 0.1);
}
// hopital-saint-louis.ts:11
inline void hopitalSaintLouis(MeshBuilder& out, const Fit& fit) { palaces::fitted(out, fit, HX, HZ, [](MeshBuilder& q) { draw(q); }); }
}  // namespace hsl_ts
}  // namespace lmf4
}  // namespace geo
