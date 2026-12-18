// lmT5b batch 5: sf/macang.ts (macangMonasteryFront, macangArtGallery, frontFrame), sf/hua-zang-si.ts (huaZangSi). `// file.ts:N`.
// signText() is sign(): documented no-op.
#pragma once
#include <array>
#include <cmath>
#include <string>
#include "kit.hpp"
#include "tower.hpp"
#include "fit.hpp"
#include "signage.hpp"
#include "../jsnum.hpp"
#include "sf_lmt1.hpp"

namespace geo {
namespace sf_lmt5_b5_ts {

namespace mc {
constexpr Rgb STONE{0.76, 0.74, 0.68};  // macang.ts:13
constexpr Rgb SHADE{0.66, 0.64, 0.58};
constexpr Rgb DARK{0.16, 0.17, 0.19};
constexpr Rgb DOOR{0.45, 0.17, 0.13};
constexpr Rgb CREAM{0.9, 0.87, 0.76};
}  // namespace mc

// macang.ts:25 frontFrame(): the Frame object as a struct of methods
struct Frame {
  MeshBuilder* out;
  double G;
  EdgeAt e;
  double L, heading;
  double ashlar;
  P2 at(double u, double o) const { return {e.mid.x + e.tx * u + e.nx * o, e.mid.z + e.tz * u + e.nz * o}; }
  void on(double u, double y, double o, double w, double h, double d, const Rgb& c) const { on(u, y, o, w, h, d, c, ashlar); }
  void on(double u, double y, double o, double w, double h, double d, const Rgb& c, double tag) const {
    const P2 p = at(u, o);
    boxAlong(*out, p.x, G + y, p.z, w / 2, h / 2, d / 2, e.heading, c, tag);
  }
  void tri(double u0, double u1, double y0, double rise, double o, const Rgb& c, double tag) const {
    const P2 a = at(u0, o), b = at(u1, o), t = at((u0 + u1) / 2, o);
    const V3 A = {a.x, G + y0, a.z}, B = {b.x, G + y0, b.z}, T = {t.x, G + y0 + rise, t.z};
    const std::array<V2, 4> UVT = {{{0, 0}, {1, 0}, {0.5, 1}, {0.5, 1}}};
    out->quad({{A, B, T, T}}, {e.nx, 0, e.nz}, UVT, c, tag);
    out->quad({{T, B, A, A}}, {-e.nx, 0, -e.nz}, UVT, c, tag);
  }
};

inline Frame frontFrame(MeshBuilder& out, const Fit& fit, double G) {
  const Ring ring = towerRing(fit);
  const EdgeAt e0 = edgeAt(ring, lmt2::edgeFacing(ring, 180));
  double u0 = INFINITY, u1 = -INFINITY, o1 = -INFINITY;
  for (const P2& p : ring) {
    const double u = (p.x - e0.mid.x) * e0.tx + (p.z - e0.mid.z) * e0.tz, o = (p.x - e0.mid.x) * e0.nx + (p.z - e0.mid.z) * e0.nz;
    u0 = jsMin(u0, u); u1 = jsMax(u1, u); o1 = jsMax(o1, o);
  }
  const double um = (u0 + u1) / 2;
  EdgeAt e = e0;
  e.L = u1 - u0;
  e.mid = P2{e0.mid.x + e0.tx * um + e0.nx * o1, e0.mid.z + e0.tz * um + e0.nz * o1};
  return Frame{&out, G, e, e.L, e.heading, surfaceTag("ashlar")};
}

// macang.ts:55
inline void macangMonasteryFront(MeshBuilder& out, const Fit& fit) {
  using namespace mc;
  const double G = jsMax(0, fit.grade ? *fit.grade : 0);
  const double H = G + 16;
  const double st = surfaceTag("ashlar");
  {
    TowerSpec s;
    s.height = H;
    Tier t = lmt1::mkTier(H, lmt1::TFB(FaceKind::punched, STONE).glass(DARK).pitch(4.5).solid(0.7).floor(8).arched().mat("ashlar"));
    TierCornice c; c.depth = 0.5; c.height = 0.8; c.colour = SHADE;
    t.cornice = c;
    s.tiers = {t};
    s.roof = Rgb{0.45, 0.45, 0.46};
    s.crown = lmt1::mkCrown("flat", 0);
    tower(out, fit, s);
  }
  const Frame f = frontFrame(out, fit, G);
  const double L = f.L, T = 6.2;
  const double pw = L - 2 * T - 1;
  for (int k = 0; k < 6; k++) {  // :70
    const double u = -pw / 2 + (k * pw) / 5;
    const P2 p = f.at(u, 3);
    prism(out, p.x, p.z, G + 0.6, G + 1.1, 0.75, 12, SHADE, st);
    prism(out, p.x, p.z, G + 1.1, G + 8.2, 0.5, 12, STONE, st, 0.44);
    prism(out, p.x, p.z, G + 8.2, G + 8.8, 0.8, 12, SHADE, st);
  }
  f.on(0, 0.3, 3.2, pw + 3, 0.6, 4.6, SHADE);
  for (const double u : {-pw * 0.3, 0.0, pw * 0.3}) {
    f.on(u, 2.6, 0.06, 2.4, 4.6, 0.08, DOOR, 0);
    f.on(u, 5.3, 0.06, 2.4, 0.8, 0.08, DARK, 0);
  }
  f.on(0, 9.6, 2.9, pw + 2.4, 1.6, 4.6, STONE);  // :83
  { const P2 l = f.at(0, 5.25); signText(out, "MACANG MONASTERY", l.x, G + 9.6, l.z, 0.55, Rgb{0.2, 0.35, 0.55}, f.heading); }  // macang.ts:90
  f.tri(-pw / 2 - 1.2, pw / 2 + 1.2, 10.4, 3, 5.2, STONE, st);
  f.tri(-pw / 2 - 0.6, pw / 2 + 0.6, 10.6, 2.6, 5.25, SHADE, st);
  for (const double s : {-1.0, 1.0}) {
    const P2 a = f.at(s * (pw / 2 + 1.2), 5.2), t = f.at(0, 5.2), b = f.at(s * (pw / 2 + 1.2), 0), c = f.at(0, 0);
    const V3 q[4] = {{a.x, G + 10.4, a.z}, {t.x, G + 13.4, t.z}, {c.x, G + 13.4, c.z}, {b.x, G + 10.4, b.z}};
    if (s > 0) out.quad({{q[0], q[1], q[2], q[3]}}, {0, 1, 0}, UVQ, Rgb{0.5, 0.5, 0.5}, surfaceTag("metal"));
    else out.quad({{q[1], q[0], q[3], q[2]}}, {0, 1, 0}, UVQ, Rgb{0.5, 0.5, 0.5}, surfaceTag("metal"));
  }
  f.on(0, 14.6, 0.08, pw, 0.6, 0.06, SHADE);  // :94
  f.on(0, H - G + 0.5, 0.2, pw, 1, 0.3, STONE);
  for (double u = -pw / 2 + 1; u < pw / 2; u += 2) f.on(u, H - G + 0.5, 0.36, 1.5, 0.6, 0.04, DARK, 0);
  for (const double s : {-1.0, 1.0}) {  // :97
    const double u = s * (L / 2 - T / 2);
    const P2 p = f.at(u, 0.4 - T / 2);
    const double x = p.x, z = p.z;
    auto sq = [&](double y0, double y1, double half, const Rgb& c) { boxAlong(out, x, G + (y0 + y1) / 2, z, half, (y1 - y0) / 2, half, f.heading, c, st); };
    sq(0, 17, T / 2, STONE);
    sq(17, 17.6, T / 2 + 0.3, SHADE);
    const P2 o2 = f.at(u, 0.42);
    boxAlong(out, o2.x, G + 12, o2.z, 0.75, 0.75, 0.05, f.heading, DARK, 0);
    sq(17.6, 22.6, T / 2 - 0.4, STONE);
    for (int side = 0; side < 4; side++) {
      const double hd = f.heading + (side * M_PI) / 2;
      const double nx = jsSin(hd), nz = jsCos(hd), ax = jsCos(hd), az = -jsSin(hd);
      for (const double v : {-0.9, 0.9}) {
        const double px = x + ax * v + nx * (T / 2 - 0.35), pz = z + az * v + nz * (T / 2 - 0.35);
        boxAlong(out, px, G + 19.8, pz, 0.5, 1.5, 0.05, hd, DARK, 0);
        boxAlong(out, px, G + 21.45, pz, 0.32, 0.18, 0.05, hd, DARK, 0);
      }
      for (const double v : {-(T / 2 - 0.6), T / 2 - 0.6}) boxAlong(out, x + ax * v + nx * (T / 2 - 0.25), G + 20.1, z + az * v + nz * (T / 2 - 0.25), 0.3, 2.5, 0.15, hd, SHADE, st);
    }
    sq(22.6, 23.4, T / 2, SHADE);
    const P2 cc = f.at(u, 0.4 - T / 2);
    prism(out, cc.x, cc.z, G + 23.4, G + 26.6, 1.9, 8, STONE, st);
    for (int k = 0; k < 8; k++) {
      const double a = ((k + 0.5) / 8) * M_PI * 2;
      boxAlong(out, cc.x + jsSin(a) * 1.92, G + 25, cc.z + jsCos(a) * 1.92, 0.35, 1, 0.04, a, DARK, 0);
    }
    prism(out, cc.x, cc.z, G + 26.6, G + 27, 2.15, 8, SHADE, st);
    prism(out, cc.x, cc.z, G + 27, G + 28.8, 1.9, 12, STONE, st, 0.6);
    prism(out, cc.x, cc.z, G + 28.8, G + 29.8, 0.18, 6, SHADE, st, 0.05);
  }
}

// macang.ts:140
inline void macangArtGallery(MeshBuilder& out, const Fit& fit) {
  using namespace mc;
  const double G = jsMax(0, fit.grade ? *fit.grade : 0);
  const double H = G + 8;
  const double cl = surfaceTag("clapboard");
  {
    TowerSpec s;
    s.height = H;
    s.tiers = {lmt1::mkTier(H, lmt1::TFB(FaceKind::blank, CREAM).mat("clapboard"))};
    s.roof = Rgb{0.45, 0.45, 0.46};
    s.crown = lmt1::mkCrown("flat", 0);
    tower(out, fit, s);
  }
  const Frame f = frontFrame(out, fit, G);
  const double L = f.L;
  const Rgb PALE{0.95, 0.93, 0.86};
  for (const double s : {-1.0, 1.0}) f.on(s * (L / 2 - 0.4), (H - G) / 2, 0.15, 0.8, H - G, 0.3, PALE, cl);
  f.on(0, H - G - 0.6, 0.2, L, 1.2, 0.4, PALE, cl);
  { const P2 l = f.at(0, 0.42); signText(out, "ART GALLERY OF THE MACANG MONASTERY", l.x, H - 0.6, l.z, 0.32, Rgb{0.25, 0.22, 0.18}, f.heading); }  // macang.ts:155
  f.tri(-L / 2 - 0.2, L / 2 + 0.2, H - G, 3.6, 0.2, CREAM, cl);
  f.tri(-L / 2 + 0.3, L / 2 - 0.3, H - G + 0.25, 3.1, 0.24, PALE, cl);
  f.on(0, 1.5, 0.12, 2.2, 3, 0.08, DOOR, 0);
  f.on(0, 3.3, 0.16, 2.8, 0.4, 0.2, PALE, cl);
  for (const double s : {-1.0, 1.0}) {
    f.on(s * L * 0.3, 3.6, 0.08, 1.1, 3.4, 0.06, DARK, 0);
    for (const double y : {2.6, 3.6, 4.6}) f.on(s * L * 0.3, y, 0.12, 1.1, 0.06, 0.04, CREAM, 0);
    f.on(s * L * 0.3, 3.6, 0.12, 0.06, 3.4, 0.04, CREAM, 0);
  }
}

// ---- hua-zang-si.ts
namespace hz {
constexpr Rgb RED{0.82, 0.24, 0.26};
constexpr Rgb GREY{0.62, 0.63, 0.65};
constexpr Rgb DARKGREY{0.33, 0.34, 0.36};
constexpr Rgb SLATE{0.3, 0.32, 0.31};
constexpr Rgb GLASS{0.16, 0.17, 0.2};
}  // namespace hz

// hua-zang-si.ts:25
inline void huaZangSi(MeshBuilder& out, const Fit& fit) {
  using namespace hz;
  const double G = jsMax(0, fit.grade ? *fit.grade : 0);
  const double H = G + 15;
  const double sh = surfaceTag("clapboard"), st = surfaceTag("ashlar");
  {
    TowerSpec s;
    s.height = H;
    BaseSpec b; b.height = 2.3; b.face = lmt1::TFB(FaceKind::blank, DARKGREY).mat("ashlar");
    s.base = b;
    s.tiers = {lmt1::mkTier(H, lmt1::TFB(FaceKind::punched, RED).glass(GLASS).pitch(4).solid(0.75).floor(6).arched().mat("clapboard"))};
    s.roof = SLATE;
    s.crown = lmt1::mkCrown("flat", 0);
    tower(out, fit, s);
  }
  const Frame f = frontFrame(out, fit, G);
  const double L = f.L, TW = jsMin(4.2, L * 0.27);
  auto lancet = [&](double u, double y0, double w, double h, double o) {  // :39
    f.on(u, y0 + h / 2, o + 0.03, w + 0.3, h + 0.3, 0.06, GREY, st);
    f.on(u, y0 + (h - w / 2) / 2, o + 0.07, w, h - w / 2, 0.05, GLASS, 0);
    for (int k = 0; k < 3; k++) f.on(u, y0 + h - w / 2 + k * (w / 6) + w / 12, o + 0.07, w * (1 - k / 3.0), w / 6, 0.05, GLASS, 0);
  };
  f.on(0, 1.15, 0.15, L, 2.3, 0.3, DARKGREY, st);
  for (int k = 0; k < 6; k++) f.on(0, 0.2 + k * 0.35, 2.4 - k * 0.38, 4.6, 0.35, 0.4, DARKGREY, st);
  f.on(0, 4, 0.35, 4, 6.4, 0.5, DARKGREY, st);
  f.on(0, 2.6, 0.62, 2.2, 3.2, 0.06, GLASS, 0);
  f.tri(-2.3, 2.3, 7.2, 3.6, 0.62, DARKGREY, st);
  f.tri(-1.4, 1.4, 7.4, 2.2, 0.66, GREY, st);
  for (const double s : {-1.0, 1.0}) {  // :52
    const P2 p = f.at(s * 2.4, 0.5);
    prism(out, p.x, p.z, G + 2.3, G + 8.8, 0.32, 8, GREY, st);
    prism(out, p.x, p.z, G + 8.8, G + 10.6, 0.36, 8, GREY, st, 0.03);
  }
  const P2 rp = f.at(0, 0.08);
  const double rx = rp.x, rz = rp.z;
  const double R = jsMin(2.7, (L - 2 * TW) / 2 - 0.3), ry = 12.2;
  for (int k = 0; k < 24; k++) {  // :59
    const double a0 = ((double)k / 24) * M_PI * 2, a1 = ((double)(k + 1) / 24) * M_PI * 2;
    const double ex = jsCos(f.heading), ez = -jsSin(f.heading), nx = jsSin(f.heading), nz = jsCos(f.heading);
    auto P = [&](double a, double r, double o) -> V3 { return {rx + ex * jsCos(a) * r + nx * o, G + ry + jsSin(a) * r, rz + ez * jsCos(a) * r + nz * o}; };
    out.quad({{P(a0, R, 0.02), P(a1, R, 0.02), P(a1, R + 0.35, 0.02), P(a0, R + 0.35, 0.02)}}, {nx, 0, nz}, UVQ, DARKGREY, 0);
    out.quad({{P(a0, 0, 0.04), P(a1, 0, 0.04), P(a1, R, 0.04), P(a0, R, 0.04)}}, {nx, 0, nz}, UVQ, Rgb{0.86, 0.86, 0.84}, 0);
  }
  for (int k = 0; k < 6; k++) {  // :65
    const double a = ((double)k / 6) * M_PI, ex = jsCos(f.heading), ez = -jsSin(f.heading);
    const double dx = ex * jsCos(a) * R, dz = ez * jsCos(a) * R, dy = jsSin(a) * R;
    const P2 sp = f.at(0, 0.16);
    strut(out, {sp.x - dx, G + ry - dy, sp.z - dz}, {sp.x + dx, G + ry + dy, sp.z + dz}, 0.08, 0.04, DARKGREY, 0);
  }
  f.tri(-(L / 2 - TW), L / 2 - TW, 15, 5, 0.02, RED, sh);  // :71
  for (const double u : {-0.9, 0.0, 0.9}) lancet(u, 16, 0.7, 2, 0);
  const P2 cp = f.at(0, 0.1);
  prism(out, cp.x, cp.z, G + 20, G + 21.2, 0.12, 4, GREY, st);
  for (const double s : {-1.0, 1.0}) {
    const double u = s * (L / 2 - TW / 2);
    lancet(u, 2.6, 2, 2.6, 0.5);
    lancet(u, 6.2, 1.1, 6.8, 0.5);
  }
  for (const double s : {-1.0, 1.0}) {  // :80
    const double u = s * (L / 2 - TW / 2);
    const P2 tp = f.at(u, -TW / 2 + 0.5);
    const double tx = tp.x, tz = tp.z;
    auto sq = [&](double y0, double y1, double half, const Rgb& c, double tag) { boxAlong(out, tx, G + (y0 + y1) / 2, tz, half, (y1 - y0) / 2, half, f.heading, c, tag); };
    sq(15, 19.5, TW / 2, RED, sh);
    for (int side = 0; side < 4; side++) {
      const double hd = f.heading + (side * M_PI) / 2;
      const double nx = jsSin(hd), nz = jsCos(hd), ax = jsCos(hd), az = -jsSin(hd);
      for (const double v : {-TW / 2 + 0.2, TW / 2 - 0.2}) boxAlong(out, tx + ax * v + nx * (TW / 2 + 0.05), G + 10.3, tz + az * v + nz * (TW / 2 + 0.05), 0.28, 10.3, 0.22, hd, GREY, st);
      for (const double v : {-0.9, 0.0, 0.9}) {
        const double bx = tx + ax * v + nx * (TW / 2 + 0.03), bz = tz + az * v + nz * (TW / 2 + 0.03);
        boxAlong(out, bx, G + 17.2, bz, 0.3, 1, 0.03, hd, GLASS, 0);
      }
    }
    sq(19.5, 19.9, TW / 2 + 0.25, DARKGREY, st);
    for (int k = 0; k < 4; k++) {
      const double a = f.heading + (k * M_PI) / 2 + M_PI / 4, r = (TW / 2 + 0.1) * M_SQRT2;
      const double px = tx + jsSin(a) * r, pz = tz + jsCos(a) * r;
      prism(out, px, pz, G + 19.9, G + 22.6, 0.22, 6, GREY, st);
      prism(out, px, pz, G + 22.6, G + 24.4, 0.26, 6, GREY, st, 0.03);
    }
    sq(20.6, 20.75, TW / 2 + 0.15, DARKGREY, st);
    prism(out, tx, tz, G + 19.9, G + 21.5, TW / 2 - 0.3, 8, GREY, st);
    prism(out, tx, tz, G + 21.5, G + 31, TW / 2 - 0.4, 8, SLATE, surfaceTag("tile"), 0.06);
  }
}

inline bool build(const std::string& k, MeshBuilder& out, const Fit& f) {
  if (k == "macangMonasteryFront") macangMonasteryFront(out, f);
  else if (k == "macangArtGallery") macangArtGallery(out, f);
  else if (k == "huaZangSi") huaZangSi(out, f);
  else return false;
  return true;
}
inline bool has(const std::string& k) { return k == "macangMonasteryFront" || k == "macangArtGallery" || k == "huaZangSi"; }

}  // namespace sf_lmt5_b5_ts
}  // namespace geo
