// lmT6: paris/orgues-de-flandre.ts (orguesDeFlandre, flandreSlab, flandreModern). `// orgues-de-flandre.ts:N` tags. Names in geo::lmt6.
#pragma once
#include <algorithm>
#include <array>
#include <cmath>
#include <functional>
#include <string>
#include <vector>
#include "fit.hpp"
#include "jsnum.hpp"
#include "js_trig.hpp"
#include "kit.hpp"
#include "models.hpp"
#include "paris_batch3_towers.hpp"

namespace geo {
namespace lmt6 {
namespace flandre_ts {
constexpr double STOREY = 2.8;  // orgues-de-flandre.ts:11
constexpr double TAG_GLASS = 6, TAG_PANEL = 15;
using P = geo::P2;
using N3 = std::array<double, 3>;
// orgues-de-flandre.ts:58
inline Ring footprint(const Fit& fit) {
  if (fit.ring && fit.ring->size() >= 3) return *fit.ring;
  return {{-fit.hx, -fit.hz}, {fit.hx, -fit.hz}, {fit.hx, fit.hz}, {-fit.hx, fit.hz}};
}
// orgues-de-flandre.ts:62
inline P lerp(const P& a, const P& b, double t) { return {a.x + (b.x - a.x) * t, a.z + (b.z - a.z) * t}; }
// orgues-de-flandre.ts:63
inline N3 side(const P& a, const P& b) {
  const double dx = b.x - a.x, dz = b.z - a.z;
  double l = jsHypot({dx, dz});
  if (l == 0) l = 1;  // || 1
  return {dz / l, 0, -dx / l};
}
// orgues-de-flandre.ts:64
inline N3 neg(const N3& n) { return {-n[0], -n[1], -n[2]}; }
// orgues-de-flandre.ts:65
inline void edges(const Ring& ring, const std::function<void(const P&, const P&, const N3&, double)>& f) {
  double sx = 0, sz = 0;
  for (const P& p : ring) sx += p.x;
  for (const P& p : ring) sz += p.z;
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
// orgues-de-flandre.ts:75
inline void wall(MeshBuilder& out, const P& a, const P& b, double y0, double y1, const N3& n, const Rgb& c, double tag) {
  const double w = jsHypot({b.x - a.x, b.z - a.z}), h = y1 - y0;
  out.quad({{V3{a.x, y0, a.z}, V3{b.x, y0, b.z}, V3{b.x, y1, b.z}, V3{a.x, y1, a.z}}}, n, {{{0, 0}, {w, 0}, {w, h}, {0, h}}}, c, tag);
}
// orgues-de-flandre.ts:79
inline void cap(MeshBuilder& out, const Ring& ring, double y, const Rgb& c) {
  const P o = ring[0];
  for (size_t i = 1; i + 1 < ring.size(); i++) {
    const P p = ring[i], q = ring[i + 1];
    out.quad({{V3{o.x, y, o.z}, V3{p.x, y, p.z}, V3{q.x, y, q.z}, V3{q.x, y, q.z}}}, {0, 1, 0}, {{{0, 0}, {1, 0}, {1, 1}, {0, 1}}}, c, 0);
  }
}
}  // namespace flandre_ts

// orgues-de-flandre.ts:16
inline void orguesDeFlandre(MeshBuilder& out, const Fit& fit) {
  batch3_towers::OrgansOpts o; o.steps = 9; o.colour = batch3_towers::ORGUES_TOWER_COLOUR;  // orgues-de-flandre.ts:17
  batch3_towers::organ(out, fit, o);
}

// orgues-de-flandre.ts:22
inline void flandreSlab(MeshBuilder& out, const Fit& fit) {
  using namespace flandre_ts;
  const Rgb conc = hex("#a9a69e"), dark = hex("#2f3439"), sill = hex("#8e8b84");
  const Ring ring = footprint(fit);
  const double H = fit.height;  // fit.height ?? 20
  const double storeys = jsMax(1, jsRound(H / STOREY)), sh = H / storeys;
  cap(out, ring, H, conc);  // orgues-de-flandre.ts:26
  edges(ring, [&](const P& a, const P& b, const N3& n, double len) {  // orgues-de-flandre.ts:27
    wall(out, a, b, 0, H, n, conc, TAG_PANEL);
    const double per = jsMax(1, std::floor(len / 2.6)), ux = (b.x - a.x) / len, uz = (b.z - a.z) / len;
    for (double s = 1; s < storeys; s++) {
      const double y = s * sh;
      const P pa = {a.x + n[0] * 0.08, a.z + n[2] * 0.08}, pb = {b.x + n[0] * 0.08, b.z + n[2] * 0.08};
      beam(out, {pa.x, y, pa.z}, {pb.x, y, pb.z}, 0.12, sill, 0.16);
      for (double i = 0; i < per; i++) {
        const P p = lerp(a, b, (i + 0.5) / per);
        const P l = {p.x - ux * 0.65 + n[0] * 0.04, p.z - uz * 0.65 + n[2] * 0.04};
        const P r = {p.x + ux * 0.65 + n[0] * 0.04, p.z + uz * 0.65 + n[2] * 0.04};
        wall(out, l, r, y + 0.4, y + sh - 0.5, n, dark, TAG_GLASS);
      }
    }
  });
}

// orgues-de-flandre.ts:84
inline void flandreModern(MeshBuilder& out, const Fit& fit) {
  using namespace flandre_ts;
  const double MOD_BAY = 3.0, MOD_FIN = 0.25, MOD_FIN_OUT = 0.35, MOD_CROWN = 1.2;  // orgues-de-flandre.ts:84
  const Rgb panel = hex("#d9d4c8"), glass = hex("#3c4a55"), fin = hex("#f0eee8");
  const Ring ring = footprint(fit);
  const double H = fit.height;  // fit.height ?? 35
  const double storeys = jsMax(1, jsRound(H / STOREY)), sh = H / storeys;
  cap(out, ring, H, panel);  // orgues-de-flandre.ts:89
  edges(ring, [&](const P& a, const P& b, const N3& n, double len) {
    wall(out, a, b, 0, H, n, panel, TAG_PANEL);
    const double per = jsMax(1, std::floor(len / MOD_BAY)), ux = (b.x - a.x) / len, uz = (b.z - a.z) / len;
    const double w = len / per;
    for (double i = 0; i < per; i++) {
      const P p = lerp(a, b, (i + 0.5) / per);
      const P l = {p.x - ux * (w / 2 - MOD_FIN) + n[0] * 0.04, p.z - uz * (w / 2 - MOD_FIN) + n[2] * 0.04};
      const P r = {p.x + ux * (w / 2 - MOD_FIN) + n[0] * 0.04, p.z + uz * (w / 2 - MOD_FIN) + n[2] * 0.04};
      for (double s = 1; s < storeys - 1; s++) wall(out, l, r, s * sh + 0.15, (s + 1) * sh - 0.35, n, glass, TAG_GLASS);
      const P f = lerp(a, b, i / per);
      if (i > 0) beam(out, {f.x + n[0] * MOD_FIN_OUT / 2, sh, f.z + n[2] * MOD_FIN_OUT / 2}, {f.x + n[0] * MOD_FIN_OUT / 2, H - MOD_CROWN, f.z + n[2] * MOD_FIN_OUT / 2}, MOD_FIN, fin, MOD_FIN_OUT);
    }
  });
}

inline bool misc1Has(const std::string& k) { return k == "orguesDeFlandre" || k == "flandreSlab" || k == "flandreModern"; }
inline bool misc1Build(const std::string& k, MeshBuilder& out, const Fit& fit) {
  if (k == "orguesDeFlandre") orguesDeFlandre(out, fit); else if (k == "flandreSlab") flandreSlab(out, fit); else if (k == "flandreModern") flandreModern(out, fit);
  else return false;
  return true;
}
}  // namespace lmt6
}  // namespace geo
