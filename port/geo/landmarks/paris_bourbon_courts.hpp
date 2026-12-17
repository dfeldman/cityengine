// landmarks/paris/palaces/bourbon-courts.ts — bourbonCourts (the Palais Bourbon's ranges and cour d'honneur). Line-by-line; `// bourbon-courts.ts:N`.
#pragma once
#include <array>
#include <cmath>
#include <vector>
#include "kit.hpp"
#include "fit.hpp"
#include "parts.hpp"
#include "jsnum.hpp"
#include "js_trig.hpp"
#include "js_atrig.hpp"
#include "models.hpp"
#include "topiary_cone.hpp"
#include "paris_palaces_common.hpp"

namespace geo {
namespace bourbon_courts_ts {

// bourbon-courts.ts:8-17
constexpr double FIXED_ = 0;
constexpr double HX = 73.5;
constexpr double HZ = 70;

// bourbon-courts.ts:25 OSM's outlines in this frame
inline std::vector<Ring> WEST_BLOCK() {
  return {
      palaces::pts({-73.3, -31.6, -61.1, -31.7, -61.1, -39.8, -61.2, -49.0, -60.5, -49.0, -60.2, -61.3, -58.0, -61.2, -7.0, -59.0, -7.9, -45.2, -8.2, -40.0, -9.0, -27.7, -8.0, -27.6, -8.5, -20.3, -7.6, -20.3, -8.4, -8.6, -9.3, -8.6, -9.8, -1.2, -10.8, -1.2, -12.0, 17.2, -9.8, 17.3, -8.7, 24.6, -13.6, 24.6, -53.1, 24.7, -59.9, 24.7, -59.9, 21.5, -60.2, 8.6, -72.4, 8.6, -72.9, 8.8}),
      palaces::pts({-64.6, -19.2, -64.6, -2.5, -55.9, -2.4, -55.9, -19.2}),
      palaces::pts({-49.8, -49.1, -49.9, -31.5, -18.0, -31.5, -17.9, -49.0}),
      palaces::pts({-46.8, -16.0, -47.0, 8.9, -42.9, 8.9, -42.8, 12.1, -25.1, 12.1, -25.2, 8.9, -22.2, 9.0, -22.3, -16.0, -25.2, -16.1, -25.3, -19.8, -42.9, -19.6, -42.9, -16.1}),
  };
}
// bourbon-courts.ts:32 the ranges round the Cour d'honneur
inline std::vector<Ring> WINGS() {
  return {
      palaces::pts({-11.8, 55.5, -13.1, 51.9, -13.2, 41.0, -11.9, 40.4, -11.2, 22.6, 1.7, 22.7, 1.6, 55.3}),
      palaces::pts({3.2, 29.0, 1.7, 29.0, -11.4, 27.6, -13.6, 24.6, -12.0, 17.2, -9.7, 16.0, 1.9, 15.9, 1.9, 17.5, 3.5, 17.5}),
      palaces::pts({34.8, 55.9, 34.7, 28.9, 34.9, 22.4, 48.3, 22.3, 48.5, 29.0, 49.8, 55.7}),
      palaces::pts({62.7, 69.8, 51.7, 69.6, 49.5, 63.0, 49.6, 60.1, 59.9, 60.4, 52.0, 25.4, 63.0, 26.2, 72.8, 66.6, 72.0, 68.5, 69.5, 69.8}),
      palaces::pts({33.1, 28.9, 48.5, 29.0, 52.0, 25.4, 51.8, 17.8, 45.9, 17.5, 45.9, 15.9, 34.3, 15.8, 33.1, 17.4}),
      palaces::pts({63.0, 26.2, 52.0, 25.4, 48.9, 25.3, 48.4, 17.6, 47.4, -0.9, 46.3, -0.8, 46.0, -8.2, 44.9, -8.1, 44.2, -20.0, 45.3, -20.1, 44.7, -27.7, 49.9, -28.2}),
      palaces::pts({52.0, 25.4, 52.5, 63.3, 63.9, 63.7, 60.6, 26.0}),
  };
}
// bourbon-courts.ts:44 the cour d'honneur's paving
inline Ring COURT() {
  return palaces::pts({-7.9, -45.2, 46.0, -45.3, 49.9, -28.2, 44.7, -27.7, 44.2, -20.0, 48.4, 17.6, 33.1, 17.4, 33.1, 28.9, 34.8, 28.9, 34.8, 44.0,
                       1.6, 44.0, 1.7, 29.0, 3.2, 29.0, 1.9, 15.9, -9.7, 16.0, -9.8, -1.2, -8.4, -8.6, -9.0, -27.7});
}

// bourbon-courts.ts:77
constexpr double EAVES = 12.6;
constexpr double RISE = 3.4;
constexpr double INSET = 1.7;
struct St { double y, h, sill; };
inline const std::array<St, 3> STOREYS = {{{0, 3.3, 0.45}, {4.4, 3.1, 0.7}, {8.6, 2.2, 0.7}}};

// bourbon-courts.ts:107 Drop the jogs under ~1 m that OSM's outlines carry, so the mansard's inset ring stays simple.
inline Ring simplify(const Ring& r, double tol = 0.9) {
  Ring ring = r;
  for (int pass = 0; pass < 4; pass++) {
    Ring keep;
    const int n = (int)ring.size();
    for (int i = 0; i < n; i++) {
      const P2 a = ring[((i - 1 + n) % n)];
      const P2 b = ring[i];
      const P2 c = !keep.empty() ? keep.back() : a;
      const P2 d = ring[(i + 1) % n];
      const double L = jsOr1(jsHypot({d.x - c.x, d.z - c.z}));
      const double off = std::fabs((d.x - c.x) * (c.z - b.z) - (c.x - b.x) * (d.z - c.z)) / L;
      if (off < tol && jsHypot({b.x - a.x, b.z - a.z}) < 4) continue;
      keep.push_back(b);
    }
    ring = keep;
  }
  return ring;
}

// bourbon-courts.ts:126
inline double area(const Ring& r) {
  double a = 0;
  for (size_t i = 0; i < r.size(); i++) {
    const P2 p = r[i];
    const P2 q = r[(i + 1) % r.size()];
    a += p.x * q.z - q.x * p.z;
  }
  return a / 2;
}

// bourbon-courts.ts:137 A plan of RANGES
inline void ranges(MeshBuilder& out, const std::vector<Ring>& raw, const palaces::Pal& p, const Rgb& copper) {
  std::vector<Ring> rings;
  for (size_t i = 0; i < raw.size(); i++) {
    const Ring s = simplify(raw[i]);
    if ((area(s) > 0) == (i == 0)) rings.push_back(s);
    else { Ring rv(s.rbegin(), s.rend()); rings.push_back(rv); }
  }
  std::vector<Ring> inner;
  for (const Ring& r : rings) inner.push_back(offsetRing(r, -INSET));
  const double bay = 3.5;
  const double win = 1.45;
  for (size_t k = 0; k < rings.size(); k++) {
    const Ring& r = rings[k];
    for (int i = 0; i < (int)r.size(); i++) {
      const EdgeAt e = edgeAt(r, i);
      auto P = [&](double u, double y, double d) -> V3 { return {e.a.x + e.tx * u + e.nx * d, y, e.a.z + e.tz * u + e.nz * d}; };
      const V3 n = {e.nx, 0, e.nz};
      auto q = [&](double u0, double u1, double y0, double y1, double d, const Rgb& c, double tag = FIXED_) {
        out.quad({{P(u0, y0, d), P(u1, y0, d), P(u1, y1, d), P(u0, y1, d)}}, n, UVQ, c, tag);
      };
      q(0, e.L, 0, EAVES, 0, p.stone);
      // bourbon-courts.ts:155 the plinth, the string courses, the cornice
      q(0, e.L, 0, 0.6, 0.08, p.deep);
      for (const double y : {4.1, 8.3}) boxAlong(out, e.mid.x + e.nx * 0.08, y, e.mid.z + e.nz * 0.08, e.L / 2, 0.13, 0.12, e.heading, p.trim);
      boxAlong(out, e.mid.x + e.nx * 0.2, EAVES - 0.35, e.mid.z + e.nz * 0.2, e.L / 2 + 0.25, 0.35, 0.5, e.heading, p.trim);
      // bourbon-courts.ts:158 the balustrade on the cornice
      const double bx = e.mid.x - e.nx * 0.05;
      const double bz = e.mid.z - e.nz * 0.05;
      boxAlong(out, bx, EAVES + 0.11, bz, e.L / 2, 0.11, 0.26, e.heading, p.trim);
      boxAlong(out, bx, EAVES + 0.92, bz, e.L / 2, 0.09, 0.28, e.heading, p.trim);
      const int nb = (int)jsMax(1, jsRound((e.L - 1.2) / bay));
      const double step = (e.L - 1.2) / nb;
      if (e.L > 1.5) {
        const int nbal = (int)jsMax(2, jsRound(e.L / 0.5));
        for (int j = 0; j <= nbal; j++) {
          const double u = (e.L * j) / nbal;
          const V3 c = P(u, 0, -0.05);
          boxAlong(out, c[0], EAVES + 0.52, c[2], 0.07, 0.3, 0.08, e.heading, p.trim);
        }
      }
      // bourbon-courts.ts:172 the mansard skirt from the eaves to the inset line
      const P2 ia = inner[k][i];
      const P2 ib = inner[k][(i + 1) % r.size()];
      out.quad({{{e.a.x, EAVES, e.a.z}, {e.b.x, EAVES, e.b.z}, {ib.x, EAVES + RISE, ib.z}, {ia.x, EAVES + RISE, ia.z}}},
               V3{e.nx * 0.9, INSET / jsHypot({INSET, RISE}), e.nz * 0.9}, UVQ, p.slate, FIXED_);
      if (e.L < 3) continue;
      for (int j = 0; j < nb; j++) {
        const double u = 0.6 + step * (j + 0.5);
        for (int si = 0; si < 3; si++) {
          const St& s = STOREYS[si];
          const double sill = s.y + s.sill;
          q(u - win / 2 - 0.2, u + win / 2 + 0.2, sill - 0.18, sill + s.h + 0.16, 0.05, p.trim);
          q(u - win / 2, u + win / 2, sill, sill + s.h, 0.09, p.glass);
          if (si == 1) boxAlong(out, P(u, 0, 0)[0] + e.nx * 0.18, sill + s.h + 0.35, P(u, 0, 0)[2] + e.nz * 0.18, win / 2 + 0.35, 0.12, 0.2, e.heading, p.trim);
        }
        // bourbon-courts.ts:186 a stone dormer in the skirt
        if (step > 2.4) {
          const double yd = EAVES + 0.5;
          const double set = INSET * (0.5 / RISE) + 0.15;
          const V3 c = P(u, 0, -set - 0.55);
          boxAlong(out, c[0], yd + 0.95, c[2], 0.62, 0.95, 0.55, e.heading, p.trim);
          q(u - 0.38, u + 0.38, yd + 0.25, yd + 1.6, -set + 0.02, p.glass);
          if (j % 2 == 0) {
            const V3 t = P(u, 0, -set - 0.4);
            boxAlong(out, t[0], yd + 2.05, t[2], 0.7, 0.16, 0.45, e.heading, p.trim);
          } else {
            const V3 t = P(u, 0, -set - 0.4);
            prism(out, t[0], t[2], yd + 1.9, yd + 2.35, 0.62, 10, p.trim, FIXED_, 0.25);
          }
        }
      }
    }
  }
  // bourbon-courts.ts:204 the copper leads over the mansard
  capPolygonWithHoles(out, inner, EAVES + RISE, copper, surfaceTag("copper"));
}

// bourbon-courts.ts:208 The south-west corner pavilion on the Rue de l'Universite (part 1459919803).
inline void pavilion(MeshBuilder& out, const palaces::Pal& p, const Rgb& copper) {
  const double x0 = -73.2, x1 = -60.3, z0 = -61.9, z1 = -49.0;
  block(out, x0, x1, z0, z1, 0, 15.6, p.stone);
  for (const double y : {4.1, 8.3, 12.5}) block(out, x0 - 0.12, x1 + 0.12, z0 - 0.12, z1 + 0.12, y - 0.12, y + 0.12, p.trim);
  block(out, x0 - 0.5, x1 + 0.5, z0 - 0.5, z1 + 0.5, 15.0, 15.6, p.trim);
  for (const std::array<double, 2> xz : {std::array<double, 2>{x0, z0}, std::array<double, 2>{x1, z0}, std::array<double, 2>{x0, z1}, std::array<double, 2>{x1, z1}})
    block(out, xz[0] - 0.3, xz[0] + 0.3, xz[1] - 0.3, xz[1] + 0.3, 0, 15.0, p.trim);
  const std::array<St, 4> storeys = {{STOREYS[0], STOREYS[1], STOREYS[2], {12.6, 1.6, 0.4}}};
  struct FP { Face f; double plane, t0, t1; };
  for (const FP& e : {FP{Face::mz, z0, x0, x1}, FP{Face::pz, z1, x0, x1}, FP{Face::mx, x0, z0, z1}, FP{Face::px, x1, z0, z1}}) {
    for (int j = 0; j < 3; j++) {
      const double t = e.t0 + ((e.t1 - e.t0) * (j + 0.5)) / 3;
      for (const St& s : storeys) {
        const double y0 = s.y + s.sill;
        const double w = 1.5;
        const double d = (e.f == Face::mz || e.f == Face::mx) ? -0.09 : 0.09;
        if (e.f == Face::mz || e.f == Face::pz) block(out, t - w / 2, t + w / 2, e.plane + d - 0.02, e.plane + d, y0, y0 + s.h, p.glass);
        else block(out, e.plane + d - 0.02, e.plane + d, t - w / 2, t + w / 2, y0, y0 + s.h, p.glass);
      }
    }
  }
  roof(out, x0 - 0.2, x1 + 0.2, z0 - 0.2, z1 + 0.2, 15.6, 3.8, (x1 - x0) / 2 + 0.2, (z1 - z0) / 2 + 0.2, p.slate);
  block(out, (x0 + x1) / 2 - 0.4, (x0 + x1) / 2 + 0.4, (z0 + z1) / 2 - 0.4, (z0 + z1) / 2 + 0.4, 19.2, 19.5, copper);
}

// bourbon-courts.ts:230 The glazed court of the western block: a ring of low galleries and the glass roof inside.
inline void glassCourt(MeshBuilder& out, const palaces::Pal& p) {
  const std::array<std::array<double, 4>, 4> gal = {{{-47.0, -42.9, -16.0, 8.9}, {-42.9, -25.2, -19.7, -16.1}, {-25.2, -22.2, -16.0, 9.0}, {-42.9, -25.2, 8.9, 12.1}}};
  for (const auto& g : gal) {
    block(out, g[0], g[1], g[2], g[3], 0, 4.0, p.stone);
    block(out, g[0] - 0.1, g[1] + 0.1, g[2] - 0.1, g[3] + 0.1, 3.7, 4.0, p.trim);
  }
  const Rgb glass = {0.42, 0.55, 0.6};
  const double x0 = -42.9, x1 = -25.2, z0 = -16.1, z1 = 8.9;
  block(out, x0, x1, z0, z1, 4.0, 9.0, shade(p.stone, 0.9));
  roof(out, x0, x1, z0, z1, 9.0, 2.6, (x1 - x0) / 2, 0.01, glass);
  // bourbon-courts.ts:240 the glazing bars
  for (double z = z0 + 1.5; z < z1; z += 1.5) {
    for (const double s : {-1.0, 1.0}) {
      const double xa = (x0 + x1) / 2 + s * (x1 - x0) / 4;
      boxAlong(out, xa, 10.3, z, (x1 - x0) / 4, 0.05, 0.05, 0, Rgb{0.3, 0.33, 0.34});
    }
  }
}

// bourbon-courts.ts:248 The small hipped block in the westernmost court (part 1460019026, 13 m).
inline void innerBlock(MeshBuilder& out, const palaces::Pal& p) {
  const double x0 = -64.6, x1 = -55.9, z0 = -19.2, z1 = -2.5;
  block(out, x0, x1, z0, z1, 0, 9.8, p.stone);
  block(out, x0 - 0.4, x1 + 0.4, z0 - 0.4, z1 + 0.4, 9.4, 9.8, p.trim);
  struct FP { Face f; double plane, t0, t1; };
  for (const FP& e : {FP{Face::mx, x0, z0, z1}, FP{Face::px, x1, z0, z1}}) {
    for (double t = e.t0 + 1.8; t < e.t1 - 1; t += 3.3) {
      for (int si = 0; si < 2; si++) {
        const St& s = STOREYS[si];
        const double d = e.f == Face::mx ? -0.09 : 0.09;
        block(out, e.plane + d - 0.02, e.plane + d, t - 0.7, t + 0.7, s.y + s.sill, s.y + s.sill + s.h, p.glass);
      }
    }
  }
  roof(out, x0 - 0.3, x1 + 0.3, z0 - 0.3, z1 + 0.3, 9.8, 3.2, 3.6, 3.6, p.slate);
}

// bourbon-courts.ts:313 yew
inline void yew(MeshBuilder& out, double x, double z) {
  const Rgb g = hex("#2f5a2c");
  prism(out, x, z, 0.28, 0.6, 0.35, 8, hex("#4a3a2a"), FIXED_);
  tp::topiaryCone(out, x, 0.6, z, 2.0, 0.62, g, TopiaryOpts{std::nullopt, x + z * 7, 0.02, std::nullopt});
}

// bourbon-courts.ts:319 lamp
inline void lamp(MeshBuilder& out, double x, double z) {
  const Rgb iron = hex("#2c3330");
  prism(out, x, z, 0.06, 0.6, 0.28, 8, iron, FIXED_, 0.2);
  prism(out, x, z, 0.6, 3.6, 0.07, 6, iron, FIXED_);
  box(out, x, 3.95, z, 0.2, 0.32, 0.2, hex("#f1e2a8"));
  prism(out, x, z, 4.27, 4.6, 0.3, 6, iron, FIXED_, 0.03);
}

// bourbon-courts.ts:327 A sphere of stacked rings.
inline void sphere(MeshBuilder& out, double x, double y, double z, double r, const Rgb& c, double tag) {
  const int rings = 10;
  for (int k = 0; k < rings; k++) {
    const double p0 = -M_PI / 2 + ((double)k / rings) * M_PI;
    const double p1 = -M_PI / 2 + ((double)(k + 1) / rings) * M_PI;
    prism(out, x, z, y + jsSin(p0) * r, y + jsSin(p1) * r, jsMax(0.01, jsCos(p0) * r), 20, c, tag, jsMax(0.01, jsCos(p1) * r), k == 0 || k == rings - 1);
  }
}

// bourbon-courts.ts:268 The cour d'honneur and what stands in it.
inline void court(MeshBuilder& out, const palaces::Pal& p) {
  // bourbon-courts.ts:270 the cobbles (granite setts)
  capPolygonWithHoles(out, std::vector<Ring>{COURT()}, 0.06, hex("#7f786e"), surfaceTag("granite"));
  const double cx = 18.2;
  const double cz = 15.0;
  // bourbon-courts.ts:274 the round lawn in its stone curb, the sphere on its pedestal
  prism(out, cx, cz, 0.06, 0.26, 5.0, 40, p.trim, FIXED_);
  prism(out, cx, cz, 0.26, 0.3, 4.6, 40, hex("#57893f"), surfaceTag("foliage"));
  block(out, cx - 0.8, cx + 0.8, cz - 0.8, cz + 0.8, 0.3, 0.55, p.trim);
  block(out, cx - 0.62, cx + 0.62, cz - 0.62, cz + 0.62, 0.55, 2.2, p.deep);
  block(out, cx - 0.75, cx + 0.75, cz - 0.75, cz + 0.75, 2.2, 2.4, p.trim);
  sphere(out, cx, 2.4 + 1.25, cz, 1.3, hex("#5d6266"), surfaceTag("granite"));
  // bourbon-courts.ts:281 the curved bench-wall behind it
  const double R = 8.2;
  const int n = 22;
  const double a0 = -1.35;
  const double a1 = 1.35;
  for (int i = 0; i < n; i++) {
    const double t0 = a0 + ((a1 - a0) * i) / n;
    const double t1 = a0 + ((a1 - a0) * (i + 1)) / n;
    const double tm = (t0 + t1) / 2;
    const double x = cx + jsSin(tm) * R;
    const double z = cz - jsCos(tm) * R;
    const double half = (R * (t1 - t0)) / 2 + 0.02;
    const double heading = jsAtan2(-jsSin(tm), jsCos(tm));  // faces the centre
    boxAlong(out, x, 0.5, z, half, 0.45, 0.35, heading, p.stone);
    boxAlong(out, x, 1.02, z, half + 0.03, 0.07, 0.45, heading, p.trim);
    if (i % 2 == 0) {
      const double xi = cx + jsSin(tm) * (R - 0.37);
      const double zi = cz - jsCos(tm) * (R - 0.37);
      boxAlong(out, xi, 0.62, zi, jsMin(half, 0.55), 0.22, 0.02, heading, hex("#2d3134"), surfaceTag("granite"));
    }
  }
  // bourbon-courts.ts:300 the two lawns either side of the path, red borders, clipped pyramid yews at their corners
  const Rgb green = hex("#57893f");
  const Rgb red = hex("#c2332b");
  for (const std::array<double, 2> xx : {std::array<double, 2>{2.5, 15.6}, std::array<double, 2>{20.8, 35.5}}) {
    const double x0 = xx[0], x1 = xx[1];
    const double z0 = -37;
    const double z1 = -1.5;
    block(out, x0, x1, z0, z1, 0.06, 0.24, p.trim);
    boxAlong(out, (x0 + x1) / 2, 0.26, (z0 + z1) / 2, (x1 - x0) / 2 - 0.25, 0.02, (z1 - z0) / 2 - 0.25, 0, green, surfaceTag("foliage"));
    const std::array<std::array<double, 4>, 4> bords = {{{x0 + 0.3, x1 - 0.3, z0 + 0.3, z0 + 1.1}, {x0 + 0.3, x1 - 0.3, z1 - 1.1, z1 - 0.3},
                                                         {x0 + 0.3, x0 + 1.1, z0 + 1.1, z1 - 1.1}, {x1 - 1.1, x1 - 0.3, z0 + 1.1, z1 - 1.1}}};
    for (const auto& bd : bords) {
      const double a = bd[0], b = bd[1], c = bd[2], d = bd[3];
      boxAlong(out, (a + b) / 2, 0.39, (c + d) / 2, (b - a) / 2, 0.11, (d - c) / 2, 0, red, surfaceTag("blossom"));
    }
    for (const double x : {x0 + 1.6, x1 - 1.6}) {
      for (const double z : {z0 + 1.6, (z0 + z1) / 2, z1 - 1.6}) yew(out, x, z);
    }
  }
  // bourbon-courts.ts:315 the lamp standards
  const std::array<std::array<double, 2>, 6> lamps = {{{16.4, -0.8}, {20.0, -0.8}, {16.4, -37.8}, {20.0, -37.8}, {11.0, 18.5}, {25.4, 18.5}}};
  for (const auto& l : lamps) lamp(out, l[0], l[1]);
}

// bourbon-courts.ts:89
inline void draw(MeshBuilder& out, double lift) {
  const palaces::Pal p = palaces::palette("#e2d8c3", "#4f575d");
  const Rgb copper = hex("#5f8c73");
  ranges(out, WEST_BLOCK(), p, copper);
  for (const Ring& r : WINGS()) ranges(out, std::vector<Ring>{r}, p, copper);
  pavilion(out, p, copper);
  glassCourt(out, p);
  innerBlock(out, p);
  MeshBuilder c;
  court(c, p);
  for (size_t i = 1; i < c.positions.size(); i += 3) c.positions[i] += lift;
  const uint32_t base = (uint32_t)(out.positions.size() / 3);
  for (double v : c.positions) out.positions.push_back(v);
  for (double v : c.normals) out.normals.push_back(v);
  for (double v : c.uvs) out.uvs.push_back(v);
  for (double v : c.colors) out.colors.push_back(v);
  for (uint32_t i : c.indices) out.indices.push_back(base + i);
}

}  // namespace bourbon_courts_ts

// bourbon-courts.ts:58
inline void bourbonCourts(MeshBuilder& out, const Fit& fit) {
  using namespace bourbon_courts_ts;
  // bourbon-courts.ts:61 the court stands on the city's ground: lifted to the highest ground under the court
  double lift = 0;
  if (fit.groundAt) {
    std::vector<P2> samples;
    for (const P2& s : COURT()) samples.push_back(s);
    samples.push_back({18, 15});
    samples.push_back({18, -20});
    samples.push_back({0, -40});
    samples.push_back({40, -40});
    for (const P2& s : samples) lift = jsMax(lift, fit.groundAt(s.x, s.z));
  }
  palaces::fitted(out, fit, HX, HZ, [lift](MeshBuilder& q) { draw(q, lift); });
}

}  // namespace geo
