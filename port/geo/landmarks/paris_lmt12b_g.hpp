// lmT12b g: paris/maison-loo.ts (maisonLoo), paris/le-bis-ensci.ts (leBisEnsci). `// file.ts:N`.
#pragma once
#include <algorithm>
#include <array>
#include <cmath>
#include <vector>
#include "kit.hpp"
#include "fit.hpp"
#include "models.hpp"
#include "../jsnum.hpp"
#include "../js_trig.hpp"

namespace geo {
namespace maison_loo_ts {
constexpr double GROUND_H = 4.6, MID_EAVES = 11.6, TOP_EAVES = 18.6, SKIRT_OUT = 1.3, SKIRT_RISE = 1.1, TOP_OUT = 1.6, TOP_RISE = 3.6, CORNER_LIFT = 0.45, INSET = 0.6;
constexpr int BAYS = 4, LOGGIA = 3;
enum class F { mz, pz, mx, px };
inline void fbox(MeshBuilder& out, F f, double u0, double u1, double d0, double d1, double y0, double y1, const Rgb& c) {  // maison-loo.ts:100
  if (f == F::mz) block(out, u0, u1, -d1, -d0, y0, y1, c);
  else if (f == F::pz) block(out, -u1, -u0, d0, d1, y0, y1, c);
  else if (f == F::mx) block(out, -d1, -d0, -u1, -u0, y0, y1, c);
  else block(out, d0, d1, u0, u1, y0, y1, c);
}
inline void latticeWindow(MeshBuilder& out, F f, double u, double wall, double y0, double w, double h, const Rgb& wood, const Rgb& glass) {  // maison-loo.ts:107
  fbox(out, f, u - w / 2, u + w / 2, wall, wall + 0.03, y0, y0 + h, glass);
  fbox(out, f, u - w / 2 - 0.1, u + w / 2 + 0.1, wall, wall + 0.1, y0 - 0.1, y0, wood);
  fbox(out, f, u - w / 2 - 0.1, u + w / 2 + 0.1, wall, wall + 0.1, y0 + h, y0 + h + 0.1, wood);
  for (int k = 0; k <= 4; k++) { const double x = u - w / 2 + (k * w) / 4; fbox(out, f, x - 0.035, x + 0.035, wall, wall + 0.08, y0, y0 + h, wood); }
  for (double y = y0 + 0.3; y < y0 + h; y += 0.3) fbox(out, f, u - w / 2, u + w / 2, wall, wall + 0.07, y - 0.03, y + 0.03, wood);
}
inline void skirt(MeshBuilder& out, double hx, double hz, double y, double o, double rise, const Rgb& tile, const Rgb& green) {  // maison-loo.ts:115
  roof(out, -hx - o, hx + o, -hz - o, hz + o, y - rise, rise, o, o, tile);
  block(out, -hx - o, hx + o, -hz - o - 0.05, -hz - o + 0.12, y - rise - 0.12, y - rise + 0.05, green);
  block(out, -hx - o, hx + o, hz + o - 0.12, hz + o + 0.05, y - rise - 0.12, y - rise + 0.05, green);
  block(out, -hx - o - 0.05, -hx - o + 0.12, -hz - o, hz + o, y - rise - 0.12, y - rise + 0.05, green);
  block(out, hx + o - 0.12, hx + o + 0.05, -hz - o, hz + o, y - rise - 0.12, y - rise + 0.05, green);
  block(out, -hx - 0.1, hx + 0.1, -hz - 0.1, hz + 0.1, y - 0.15, y + 0.1, green);
  for (int sx : {-1, 1}) for (int sz : {-1, 1}) {
    for (int k = 0; k < 3; k++) {
      const double r = o + 0.15 * k, lift = (CORNER_LIFT * (k + 1)) / 3;
      block(out, sx * (hx + r) - 0.35, sx * (hx + r) + 0.35, sz * (hz + r) - 0.35, sz * (hz + r) + 0.35, y - rise + lift - 0.15, y - rise + lift, tile);
    }
  }
}
inline void column(MeshBuilder& out, double x, double z, double y0, double y1, double r, const Rgb& c) {  // maison-loo.ts:130
  block(out, x - r, x + r, z - r * 0.42, z + r * 0.42, y0, y1, c);
  block(out, x - r * 0.42, x + r * 0.42, z - r, z + r, y0, y1, c);
  block(out, x - r * 0.75, x + r * 0.75, z - r * 0.75, z + r * 0.75, y0, y1, c);
}
}  // namespace maison_loo_ts

inline void maisonLoo(MeshBuilder& out, const Fit& fit) {  // maison-loo.ts:27
  using namespace maison_loo_ts;
  const Rgb red = hex("#c2493c"), pier = shade(hex("#c2493c"), 0.86), tile = hex("#6b4436"), green = hex("#3f6b55");
  const Rgb gold = hex("#b89a5a"), lattice = hex("#8a6a42"), dark = hex("#2a2422"), iron = hex("#26282a");
  const double hx = fit.hx, hz = fit.hz, ux = hx - INSET, uz = hz - INSET;
  block(out, -hx, hx, -hz, hz, 0, GROUND_H, red);
  block(out, -ux, ux, -uz, uz, GROUND_H, TOP_EAVES, red);
  skirt(out, hx, hz, GROUND_H, SKIRT_OUT, SKIRT_RISE, tile, green);
  skirt(out, ux, uz, MID_EAVES, SKIRT_OUT, SKIRT_RISE, tile, green);
  skirt(out, ux, uz, TOP_EAVES, TOP_OUT, 1.2, tile, green);
  roof(out, -ux - 0.2, ux + 0.2, -uz - 0.2, uz + 0.2, TOP_EAVES + 1.0, TOP_RISE, ux * 0.55, uz * 0.25, tile);
  const double ry = TOP_EAVES + 1.0 + TOP_RISE;
  block(out, -ux * 0.48, ux * 0.48, -uz * 0.78, uz * 0.78, ry - 0.15, ry + 0.25, green);
  for (F f : {F::mz, F::pz, F::mx, F::px}) {
    const bool zf = f == F::mz || f == F::pz;
    const double half = zf ? ux : uz, ghalf = zf ? hx : hz;
    const double wall = zf ? uz : ux, gwall = zf ? hz : hx;
    const double bw = (2 * half) / BAYS;
    for (int i = 0; i <= BAYS; i++) fbox(out, f, -half + i * bw - 0.25, -half + i * bw + 0.25, wall, wall + 0.12, GROUND_H, TOP_EAVES, pier);
    for (double y : {MID_EAVES - 0.9, TOP_EAVES - 0.9, GROUND_H + 3.1}) fbox(out, f, -half, half, wall, wall + 0.08, y, y + 0.55, gold);
    for (int i = 0; i < BAYS; i++) {
      const double u = -half + (i + 0.5) * bw;
      const double WY[4][2] = {{GROUND_H + 0.9, 2.0}, {GROUND_H + 4.0, 1.8}, {MID_EAVES + 1.3, 2.0}, {MID_EAVES + 4.0, 1.9}};
      for (const auto& yh : WY) {
        const double y0 = yh[0], h = yh[1];
        if (f == F::mz && y0 < GROUND_H + 3 && std::abs(i + 0.5 - BAYS / 2.0) < LOGGIA / 2.0) continue;
        latticeWindow(out, f, u, wall, y0, jsMin(1.5, bw * 0.5), h, lattice, dark);
      }
      fbox(out, f, u - bw * 0.42, u + bw * 0.42, wall, wall + 0.1, GROUND_H + 0.2, GROUND_H + 0.8, lattice);
    }
    const double gb = (2 * ghalf) / BAYS;
    for (int i = 0; i < BAYS; i++) {
      const double u = -ghalf + (i + 0.5) * gb;
      if (f == F::mz && i == 0) {
        fbox(out, f, u - 1.0, u + 1.0, gwall, gwall + 0.06, 0, 2.9, dark);
        fbox(out, f, u - 1.6, u + 1.6, gwall + 0.4, gwall + 1.4, 3.3, 3.6, tile);
      } else latticeWindow(out, f, u, gwall, 1.0, jsMin(1.3, gb * 0.45), 2.4, lattice, dark);
    }
    const double rw = gwall + 1.8;
    fbox(out, f, -ghalf - 1.8, ghalf + 1.8, rw, rw + 0.3, 0, 0.45, hex("#b9b5aa"));
    for (double u = -ghalf - 1.8; u <= ghalf + 1.8; u += 0.22) fbox(out, f, u - 0.02, u + 0.02, rw + 0.12, rw + 0.16, 0.45, 2.1, iron);
    fbox(out, f, -ghalf - 1.8, ghalf + 1.8, rw + 0.1, rw + 0.18, 2.0, 2.1, iron);
  }
  const double lw = (2 * ux) / BAYS, z = -uz;
  block(out, -lw * LOGGIA / 2, lw * LOGGIA / 2, z - 0.02, z + 0.02, GROUND_H + 0.8, GROUND_H + 3.0, dark);
  for (int k = 0; k <= LOGGIA * 2; k++) {
    const double x = -lw * LOGGIA / 2 + (k * lw) / 2;
    maison_loo_ts::column(out, x, z - 0.8, GROUND_H + 0.8, GROUND_H + 3.1, 0.22, red);
  }
  block(out, -lw * LOGGIA / 2 - 0.3, lw * LOGGIA / 2 + 0.3, z - 1.1, z, GROUND_H + 2.6, GROUND_H + 3.1, lattice);
  block(out, -lw * LOGGIA / 2 - 0.3, lw * LOGGIA / 2 + 0.3, z - 1.1, z, GROUND_H + 3.1, GROUND_H + 3.4, red);
  block(out, -lw * LOGGIA / 2 - 0.3, lw * LOGGIA / 2 + 0.3, z - 1.1, z, GROUND_H + 0.6, GROUND_H + 0.8, red);
}

namespace le_bis_ensci_ts {
constexpr double GROUND_H = 4.4, SOFFIT = 1.0, STOREY = 2.9, RECESS = 0.9, PIER_W = 0.55, V_SPAN = 4.2, GLASS_FACING = -0.2, LOUVRE = 0.9, MULLION = 2.4, WIN_BAY = 3.0;
constexpr double WIN_W = 1.1, WIN_H = 1.6, WIN_SILL = 0.7, SPIKE_H = 5.5, TAG_GLASS = 6, TAG_PANEL = 15;
constexpr int STOREYS = 7;
struct P { double x, z; };
using N3 = std::array<double, 3>;
inline P lerp(const P& a, const P& b, double t) { return {a.x + (b.x - a.x) * t, a.z + (b.z - a.z) * t}; }  // :112
inline P shrink(const P& p, double cx, double cz, double d) {  // :113
  const double dx = cx - p.x, dz = cz - p.z;
  double l = jsHypot({dx, dz}); if (l == 0) l = 1;
  return {p.x + dx / l * jsMin(d, l * 0.5), p.z + dz / l * jsMin(d, l * 0.5)};
}
inline N3 side(const P& a, const P& b) { const double dx = b.x - a.x, dz = b.z - a.z; double l = jsHypot({dx, dz}); if (l == 0) l = 1; return {dz / l, 0, -dx / l}; }  // :117
inline N3 neg(const N3& n) { return {-n[0], -n[1], -n[2]}; }
template <class Fn>
inline void edges(const std::vector<P>& ring, Fn f) {  // :119
  double sx = 0, sz = 0;
  for (const auto& p : ring) sx += p.x;
  for (const auto& p : ring) sz += p.z;
  const double cx = sx / ring.size(), cz = sz / ring.size();
  for (size_t i = 0; i < ring.size(); i++) {
    const P a = ring[i], b = ring[(i + 1) % ring.size()];
    const double len = jsHypot({b.x - a.x, b.z - a.z});
    if (len < 0.3) continue;
    N3 n = side(a, b);
    if (n[0] * ((a.x + b.x) / 2 - cx) + n[2] * ((a.z + b.z) / 2 - cz) < 0) n = neg(n);
    f(a, b, n, len);
  }
}
inline void wall(MeshBuilder& out, const P& a, const P& b, double y0, double y1, const N3& n, const Rgb& c, double tag) {  // :130
  const double w = jsHypot({b.x - a.x, b.z - a.z}), h = y1 - y0;
  out.quad({{V3{a.x, y0, a.z}, V3{b.x, y0, b.z}, V3{b.x, y1, b.z}, V3{a.x, y1, a.z}}}, n, std::array<V2, 4>{{{0, 0}, {w, 0}, {w, h}, {0, h}}}, c, tag);
}
inline void under(MeshBuilder& out, const P& a, const P& b, const P& ia, const P& ib, double y, const Rgb& c) {  // :134
  out.quad({{V3{a.x, y, a.z}, V3{b.x, y, b.z}, V3{ib.x, y, ib.z}, V3{ia.x, y, ia.z}}}, V3{0, -1, 0}, UVQ, c, FIXED);
}
inline void cap(MeshBuilder& out, const std::vector<P>& ring, double y, const Rgb& c) {  // :137
  const P o = ring[0];
  for (size_t i = 1; i + 1 < ring.size(); i++) {
    const P p = ring[i], q = ring[i + 1];
    out.quad({{V3{o.x, y, o.z}, V3{p.x, y, p.z}, V3{q.x, y, q.z}, V3{q.x, y, q.z}}}, V3{0, 1, 0}, UVQ, c, FIXED);
  }
}
}  // namespace le_bis_ensci_ts

inline void leBisEnsci(MeshBuilder& out, const Fit& fit) {  // le-bis-ensci.ts:30
  using namespace le_bis_ensci_ts;
  const Rgb panel = hex("#6e6a64"), glassC = hex("#9fb6cc"), frame = hex("#7d7468"), pier = hex("#dcdcd6");
  const Rgb soffit = hex("#2e2c2a"), dark = hex("#2a3138"), orange = hex("#e8742a"), pink = hex("#cf5468"), white = hex("#f2f2ee");
  std::vector<P> ring;
  if (fit.ring && fit.ring->size() >= 3) { for (const auto& p : *fit.ring) ring.push_back({p.x, p.z}); }
  else ring = {{-fit.hx, -fit.hz}, {fit.hx, -fit.hz}, {fit.hx, fit.hz}, {-fit.hx, fit.hz}};
  double sx = 0, sz = 0;
  for (const auto& p : ring) sx += p.x;
  for (const auto& p : ring) sz += p.z;
  const double cx = sx / ring.size(), cz = sz / ring.size();
  std::vector<P> inner;
  for (const auto& p : ring) inner.push_back(shrink(p, cx, cz, RECESS));
  const double y1 = GROUND_H + SOFFIT, top = y1 + STOREY * STOREYS;
  cap(out, inner, 0.05, soffit);
  cap(out, ring, top, panel);
  edges(ring, [&](const P& a, const P& b, const N3& n, double len) {
    const bool glass = n[2] < GLASS_FACING;
    const P ia = shrink(a, cx, cz, RECESS), ib = shrink(b, cx, cz, RECESS);
    wall(out, ia, ib, 0, GROUND_H, n, dark, TAG_GLASS);
    wall(out, a, b, GROUND_H, y1, n, soffit, FIXED);
    under(out, a, b, ia, ib, GROUND_H, soffit);
    const double vs = jsMax(1, jsRound(len / V_SPAN));
    for (int i = 0; i < vs; i++) {
      const P p0 = lerp(a, b, i / vs), pm = lerp(a, b, (i + 0.5) / vs), p1 = lerp(a, b, (i + 1) / vs);
      beam(out, {p0.x, GROUND_H, p0.z}, {pm.x, 0, pm.z}, PIER_W / 2, pier);
      beam(out, {pm.x, 0, pm.z}, {p1.x, GROUND_H, p1.z}, PIER_W / 2, pier);
    }
    if (glass) {
      wall(out, a, b, y1, top, n, glassC, FIXED);
      auto o = [&](const P& p, double d) -> P { return {p.x + n[0] * d, p.z + n[2] * d}; };
      const double m = jsMax(1, jsRound(len / MULLION));
      for (int i = 0; i <= m; i++) { const P p = o(lerp(a, b, i / m), 0.08); beam(out, {p.x, y1, p.z}, {p.x, top, p.z}, 0.07, frame); }
      for (int s = 0; s <= STOREYS; s += 2) { const double y = y1 + s * STOREY; const P pa = o(a, 0.1), pb = o(b, 0.1); beam(out, {pa.x, y, pa.z}, {pb.x, y, pb.z}, 0.09, frame); }
      for (double y = y1 + LOUVRE; y < top; y += LOUVRE) {
        const P pa = o(a, 0.2), pb = o(b, 0.2);
        beam(out, {pa.x, y, pa.z}, {pb.x, y, pb.z}, 0.02, frame, 0.07);
      }
    } else {
      wall(out, a, b, y1, top, n, panel, TAG_PANEL);
      const double per = jsMax(1, std::floor(len / WIN_BAY));
      for (int s = 0; s < STOREYS; s++) for (int i = 0; i < per; i++) {
        if ((s * 5 + i * 3) % 7 == 3) continue;
        const double t = (i + 0.5) / per;
        const P p = lerp(a, b, t);
        const double y = y1 + s * STOREY + WIN_SILL, ux = (b.x - a.x) / len, uz = (b.z - a.z) / len;
        const P l{p.x - ux * WIN_W / 2 + n[0] * 0.04, p.z - uz * WIN_W / 2 + n[2] * 0.04};
        const P r{p.x + ux * WIN_W / 2 + n[0] * 0.04, p.z + uz * WIN_W / 2 + n[2] * 0.04};
        wall(out, l, r, y, y + WIN_H * 0.68, n, dark, TAG_GLASS);
        wall(out, l, r, y + WIN_H * 0.68, y + WIN_H, n, ((s + i) % 3 == 0) ? pink : orange, FIXED);
        const P f{r.x + n[0] * 0.25, r.z + n[2] * 0.25};
        beam(out, {f.x, y, f.z}, {f.x, y + WIN_H, f.z}, 0.06, panel, 0.3);
      }
    }
  });
  size_t k = 0;
  for (size_t i = 1; i < ring.size(); i++) if (ring[i].z < ring[k].z) k = i;
  const P v = ring[k], w = shrink(v, cx, cz, 3.5);
  const N3 sd = side(v, w);
  out.quad({{V3{v.x, top, v.z}, V3{w.x, top, w.z}, V3{v.x, top + SPIKE_H, v.z}, V3{v.x, top + SPIKE_H, v.z}}}, sd, UVQ, white, FIXED);
  out.quad({{V3{w.x, top, w.z}, V3{v.x, top, v.z}, V3{v.x, top + SPIKE_H, v.z}, V3{v.x, top + SPIKE_H, v.z}}}, neg(sd), UVQ, white, FIXED);
}
}  // namespace geo
