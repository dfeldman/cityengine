// lmT25: paris/expo/{hall,pavilion1,pavilion4,pavilion5,pavilion6,pavilion7}.ts. Line-by-line; `// file.ts:N` tags. Names in geo::lmt25::expo_ts.
#pragma once
#include <algorithm>
#include <cmath>
#include <functional>
#include <limits>
#include <string>
#include <vector>
#include "fit.hpp"
#include "kit.hpp"
#include "models.hpp"
#include "../jsnum.hpp"
#include "../js_trig.hpp"

namespace geo {
namespace lmt25 {
namespace expo_ts {

using P = P2;
using Fn = std::function<double(double, double)>;
inline const double GLASS = surfaceTag("glass");  // hall.ts:15
inline const double METAL = surfaceTag("metal");

// hall.ts:17
inline Ring ringOf(const Fit& fit) {
  if (fit.ring && fit.ring->size() > 0) return *fit.ring;
  return {{-fit.hx, -fit.hz}, {fit.hx, -fit.hz}, {fit.hx, fit.hz}, {-fit.hx, fit.hz}};
}

struct WallOpts {  // hall.ts:20
  double base = 0; Rgb clad{0, 0, 0}, glass{0, 0, 0};
  bool hasGlassTag = false; double glassTag = 0;
  std::function<Rgb(int, const P&, const P&, double, double, double)> glassFor;
  double step = 1;
  double mull = 0; bool hasMullColour = false; Rgb mullColour{0, 0, 0};
};

// hall.ts:44 Walls round the ring from the ground to `top(x, z)`.
inline void hallWalls(MeshBuilder& out, const Ring& ring, const Fn& top, const WallOpts& o) {
  double acc = 0;
  for (size_t i = 0; i < ring.size(); i++) { const P& a = ring[i]; const P& b = ring[(i + 1) % ring.size()]; acc = acc + (a.x * b.z - b.x * a.z); }
  const double sgn = acc < 0 ? -1 : 1;
  for (size_t i = 0; i < ring.size(); i++) {
    const P a = ring[i], b = ring[(i + 1) % ring.size()];
    const double l = jsHypot({b.x - a.x, b.z - a.z});
    if (l < 0.3) continue;
    const double nx = (sgn * (b.z - a.z)) / l, nz = (-sgn * (b.x - a.x)) / l;
    const double m = jsMax(1, std::ceil(l / o.step));
    for (int s = 0; s < (int)m; s++) {
      const double t0 = s / m, t1 = (s + 1) / m;
      const double x0 = a.x + (b.x - a.x) * t0, z0 = a.z + (b.z - a.z) * t0, x1 = a.x + (b.x - a.x) * t1, z1 = a.z + (b.z - a.z) * t1;
      const double h0 = top(x0, z0), h1 = top(x1, z1), bs = std::min({o.base, h0, h1});
      out.quad({V3{x0, 0, z0}, V3{x1, 0, z1}, V3{x1, bs, z1}, V3{x0, bs, z0}}, {nx, 0, nz}, UVQ, o.clad, METAL);
      const Rgb g = o.glassFor ? o.glassFor((int)i, a, b, nx, nz, (t0 + t1) / 2 * l) : o.glass;
      const double off = 0.05;
      out.quad({V3{x0 + nx * off, bs, z0 + nz * off}, V3{x1 + nx * off, bs, z1 + nz * off}, V3{x1 + nx * off, h1, z1 + nz * off}, V3{x0 + nx * off, h0, z0 + nz * off}}, {nx, 0, nz}, UVQ, g,
               o.glassFor ? (o.hasGlassTag ? o.glassTag : GLASS) : GLASS);
    }
    if (o.mull != 0) {
      const double n = std::floor(l / o.mull), ux = (b.x - a.x) / l, uz = (b.z - a.z) / l, w = 0.25;
      for (int k = 1; k < n; k++) {
        const double s = (k * l) / n;
        const P p0 = {a.x + ux * (s - w), a.z + uz * (s - w)}, p1 = {a.x + ux * (s + w), a.z + uz * (s + w)};
        out.quad({V3{p0.x + nx * 0.12, o.base, p0.z + nz * 0.12}, V3{p1.x + nx * 0.12, o.base, p1.z + nz * 0.12}, V3{p1.x + nx * 0.12, top(p1.x, p1.z), p1.z + nz * 0.12}, V3{p0.x + nx * 0.12, top(p0.x, p0.z), p0.z + nz * 0.12}},
                 {nx, 0, nz}, UVQ, o.hasMullColour ? o.mullColour : o.clad, METAL);
      }
    }
  }
}

// hall.ts:73 A roof surface y = f(x, z) over the ring, scanned in strips.
inline void scanRoof(MeshBuilder& out, const Ring& ring, const Fn& f, double dz, double dx, const Rgb& c, double tag = 0) {
  double zMin = std::numeric_limits<double>::infinity(), zMax = -std::numeric_limits<double>::infinity();
  for (const P& p : ring) { zMin = jsMin(zMin, p.z); zMax = jsMax(zMax, p.z); }
  const double n = jsMax(1, std::ceil((zMax - zMin) / dz)), h = (zMax - zMin) / n;
  auto nrm = [&](double x, double z) -> V3 {
    const double e = 0.5, gx = (f(x + e, z) - f(x - e, z)) / (2 * e), gz = (f(x, z + e) - f(x, z - e)) / (2 * e), l = jsHypot({gx, 1, gz});
    return {-gx / l, 1 / l, -gz / l};
  };
  for (int k = 0; k < (int)n; k++) {
    const double z0 = zMin + k * h, z1 = z0 + h, zc = z0 + h / 2;
    std::vector<double> xs;
    for (size_t i = 0; i < ring.size(); i++) {
      const P& a = ring[i]; const P& b = ring[(i + 1) % ring.size()];
      if ((a.z <= zc) != (b.z <= zc)) xs.push_back(a.x + ((zc - a.z) / (b.z - a.z)) * (b.x - a.x));
    }
    std::sort(xs.begin(), xs.end());
    for (size_t j = 0; j + 1 < xs.size(); j += 2) {
      const double xa = xs[j], xb = xs[j + 1], m = jsMax(1, std::ceil((xb - xa) / dx));
      for (int s = 0; s < (int)m; s++) {
        const double p0 = xa + ((xb - xa) * s) / m, p1 = xa + ((xb - xa) * (s + 1)) / m, q = (p0 + p1) / 2;
        out.quad({V3{p0, f(p0, z0), z0}, V3{p1, f(p1, z0), z0}, V3{p1, f(p1, z1), z1}, V3{p0, f(p0, z1), z1}}, nrm(q, zc), UVQ, c, tag);
      }
    }
  }
}

struct ShedOpts { double h = 0, rise = 0; WallOpts wall; Rgb roof{0, 0, 0}; };
// hall.ts:94 A flat-roofed shed: walls to `h`, a flat cap, optionally a shallow gable along x (`rise` m).
inline void shed(MeshBuilder& out, const Fit& fit, const ShedOpts& o) {
  const Ring ring = ringOf(fit);
  const double h = o.h;
  hallWalls(out, ring, [h](double, double) { return h; }, o.wall);
  if (o.rise > 0) {
    const double zc = 0;
    double hz = -std::numeric_limits<double>::infinity();
    for (const P& p : ring) hz = jsMax(hz, std::abs(p.z - zc));
    hz = jsOr1(hz);
    const double rise = o.rise;
    scanRoof(out, ring, [=](double, double z) { return h + rise * (1 - jsMin(1, std::abs(z - zc) / hz)); }, 4, 1e6, o.roof);
  } else capPolygon(out, ring, o.h, o.roof, 0);
}

// pavilion4.ts:8
inline void pavilion4(MeshBuilder& out, const Fit& fit) {
  const double H = 14, RISE = 2.5;
  ShedOpts o; o.h = H; o.rise = RISE; o.roof = hex("#c9cfd2");
  o.wall.base = H - 3; o.wall.clad = hex("#aab4ba"); o.wall.glass = hex("#7d8b94"); o.wall.step = 60;
  shed(out, fit, o);
}
// pavilion6.ts:8
inline void pavilion6(MeshBuilder& out, const Fit& fit) {
  const double H = 13, RISE = 2;
  ShedOpts o; o.h = H; o.rise = RISE; o.roof = hex("#bfc5c7");
  o.wall.base = H - 2.5; o.wall.clad = hex("#d3d6d6"); o.wall.glass = hex("#8d969b"); o.wall.step = 60;
  shed(out, fit, o);
}
// pavilion7.ts:11
inline void pavilion7(MeshBuilder& out, const Fit& fit) {
  const double BASE = 6, STEP = 40, MULL = 6, LIGHTS = 6, LIGHT_W = 0.06, LIGHT_UP = 1.4;
  const Ring ring = ringOf(fit);
  const double H = fit.height;
  WallOpts w; w.base = BASE; w.clad = hex("#9aa2a6"); w.glass = hex("#5f7f90"); w.step = STEP; w.mull = MULL; w.hasMullColour = true; w.mullColour = hex("#d5d9db");
  hallWalls(out, ring, [H](double, double) { return H; }, w);
  capPolygon(out, ring, H, hex("#d9dcdd"), 0);
  const double ww = fit.hz * LIGHT_W * 2;
  for (int i = 0; i < (int)LIGHTS; i++) {
    const double z = -fit.hz * 0.7 + (i / (LIGHTS - 1)) * fit.hz * 1.4;
    box(out, 0, H + LIGHT_UP / 2, z, fit.hx * 0.7, LIGHT_UP / 2, ww / 2, hex("#6e8fa0"), GLASS);
  }
}
// pavilion1.ts:16
inline void pavilion1(MeshBuilder& out, const Fit& fit) {
  const double BASE = 5, STEP = 4, FRONT_NZ = -0.5, PANEL = 8;
  const char* COLOURS[7] = {"#c8453d", "#e08a2e", "#e8c63a", "#6aa84f", "#3f9fb5", "#3b62a8", "#8a4fa0"};
  const Ring ring = ringOf(fit);
  std::vector<Rgb> cols;
  for (const char* c : COLOURS) cols.push_back(hex(c));
  const Rgb side = hex("#7f9aa8");
  const double H = fit.height;
  WallOpts w; w.base = BASE; w.hasGlassTag = true; w.glassTag = 0; w.clad = hex("#aeb4b7"); w.glass = side; w.step = STEP; w.mull = 0;
  w.glassFor = [=](int, const P&, const P&, double, double nz, double u) -> Rgb { return nz < FRONT_NZ ? cols[(size_t)((long long)std::floor(u / PANEL) % (long long)cols.size())] : side; };
  hallWalls(out, ring, [H](double, double) { return H; }, w);
  capPolygon(out, ring, fit.height, hex("#c6cacc"), 0);
}
// pavilion5.ts:11
inline void pavilion5(MeshBuilder& out, const Fit& fit) {
  const double AMP = 3.2, COUNT = 6, DIR = 0, PHASE = -3.141592653589793 / 2;
  const double BASE = 4, STEP = 8, STRIP = 3, SAMPLE = 5, MULL = 9;
  const Ring ring = ringOf(fit);
  const double eave = fit.height - 2 * AMP;
  const double d = (DIR * 3.141592653589793) / 180, c = jsCos(d), s = jsSin(d);
  const double lam = (2 * fit.hx) / COUNT;
  const Fn y = [=](double x, double z) { return eave + AMP * (1 + jsSin((2 * 3.141592653589793 * (x * c + z * s)) / lam + PHASE)); };
  WallOpts w; w.base = BASE; w.clad = hex("#cfd3d4"); w.glass = hex("#9db4c0"); w.step = STEP; w.mull = MULL; w.hasMullColour = true; w.mullColour = hex("#8c9498");
  hallWalls(out, ring, y, w);
  scanRoof(out, ring, y, STRIP, SAMPLE, hex("#eceeee"));
}

}  // namespace expo_ts
}  // namespace lmt25
}  // namespace geo
