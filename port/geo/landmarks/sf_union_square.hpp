// landmarks/sf/districts/union-square.ts — the custom (non-tower-row) Union Square builders. Line-by-line; `// union-square.ts:N` tags. (agent sfP20)
// sign() is a documented no-op (signage.hpp): letters() draws nothing into the mesh. The tower-only rows live in sf_union_square_rows.hpp.
#pragma once
#include "../furniture_marks.hpp"
#include <algorithm>
#include <cmath>
#include <functional>
#include <map>
#include <optional>
#include <set>
#include <string>
#include <vector>
#include "kit.hpp"
#include "tower.hpp"
#include "parts.hpp"
#include "signage.hpp"
#include "../jsnum.hpp"
#include "../js_trig.hpp"
#include "../js_tan.hpp"
#include "../js_atrig.hpp"

namespace geo {
namespace sf_union_square_ts {

using Rgb3 = Rgb;
constexpr double LIT = 0.5;  // union-square.ts:377
const Rgb DARK_GLASS{0.17, 0.19, 0.21}, COPPER_GREEN{0.24, 0.36, 0.3}, AWNING_RED{0.6, 0.12, 0.12}, GOLD_LEAF{0.78, 0.63, 0.25};  // :372-375
inline double hyp(double a, double b) { return jsHypot({a, b}); }

// union-square.ts:31
inline P2 centroidOf(const Ring& r) {
  double a = 0, cx = 0, cz = 0;
  for (size_t i = 0; i < r.size(); i++) {
    const P2 p = r[i], q = r[(i + 1) % r.size()];
    const double c = p.x * q.z - q.x * p.z;
    a += c; cx += (p.x + q.x) * c; cz += (p.z + q.z) * c;
  }
  if (std::fabs(a) < 1e-6) { double sx = 0, sz = 0; for (const P2& p : r) { sx += p.x; } for (const P2& p : r) { sz += p.z; } return {sx / r.size(), sz / r.size()}; }
  return {cx / (3 * a), cz / (3 * a)};
}
// :45
inline double segDist(const P2& p, const P2& a, const P2& b) {
  const double dx = b.x - a.x, dz = b.z - a.z;
  const double t = jsMax(0, jsMin(1, ((p.x - a.x) * dx + (p.z - a.z) * dz) / jsOr1(dx * dx + dz * dz)));
  return hyp(p.x - a.x - dx * t, p.z - a.z - dz * t);
}
// :52
inline double ringDist(const P2& p, const Ring& r) {
  double d = INFINITY;
  for (size_t i = 0; i < r.size(); i++) d = jsMin(d, segDist(p, r[i], r[(i + 1) % r.size()]));
  return d;
}

// :58 Frame
struct Frame {
  Ring ring;
  std::function<P2(double, double)> at;
  std::function<P2(double, double)> dir;
};

// :78
inline Frame gridFrame(const Fit& fit, const std::vector<double>& ref, double fx = 0, double fz = 0) {
  const Ring ring = towerRing(fit);
  Ring R;
  for (size_t i = 0; i + 1 < ref.size(); i += 2) R.push_back({ref[i], ref[i + 1]});
  const P2 c = centroidOf(ring);
  auto score = [&](double th) -> double {
    const double cs = jsCos(th), sn = jsSin(th);
    Ring T;
    for (const P2& p : R) T.push_back({c.x + p.x * cs - p.z * sn, c.z + p.x * sn + p.z * cs});
    double s = 0;
    for (const P2& p : T) s += ringDist(p, ring);
    for (const P2& p : ring) s += ringDist(p, T);
    return s / (T.size() + ring.size());
  };
  std::vector<double> at;
  for (double d = 0; d < 360; d += 1) at.push_back(score((d * M_PI) / 180));
  struct Min { double d, s; };
  std::vector<Min> minima;
  for (int d = 0; d < 360; d++) {
    if (at[d] > at[(d + 359) % 360] || at[d] > at[(d + 1) % 360]) continue;
    double bd = d, bs = at[d];
    for (double e = d - 1; e <= d + 1; e += 0.1) { const double s = score((e * M_PI) / 180); if (s < bs) { bs = s; bd = e; } }
    minima.push_back({bd, bs});
  }
  if (minima.empty()) minima.push_back({0, at[0]});
  double bestS = INFINITY;
  for (const Min& m : minima) bestS = jsMin(bestS, m.s);
  std::vector<Min> near;
  for (const Min& m : minima) if (m.s < bestS + 0.15) near.push_back(m);
  auto aim = [&](const Min& m) -> double {
    if (!fx && !fz) return 0;
    const double th = (m.d * M_PI) / 180;
    return -(fx * jsSin(th) + fz * jsCos(th));
  };
  std::stable_sort(near.begin(), near.end(), [&](const Min& p, const Min& q) {
    const double r = (aim(q) - aim(p) > 0.3 ? 1 : aim(p) - aim(q) > 0.3 ? -1 : p.s - q.s);
    return r < 0;
  });
  const double th = (near[0].d * M_PI) / 180;
  const double cs = jsCos(th), sn = jsSin(th);
  Frame f;
  f.ring = ring;
  f.at = [=](double x, double z) -> P2 { return {c.x + x * cs - z * sn, c.z + x * sn + z * cs}; };
  f.dir = [=](double x, double z) -> P2 { return {x * cs - z * sn, x * sn + z * cs}; };
  return f;
}

// :124
inline Ring clip(const Ring& ring, const Frame& f, double px, double pz, double nx, double nz) {
  const P2 o = f.at(px, pz);
  const P2 n = f.dir(nx, nz);
  auto side = [&](const P2& p) { return (p.x - o.x) * n.x + (p.z - o.z) * n.z; };
  Ring outp;
  for (size_t i = 0; i < ring.size(); i++) {
    const P2 a = ring[i], b = ring[(i + 1) % ring.size()];
    const double sa = side(a), sb = side(b);
    if (sa <= 0) outp.push_back(a);
    if ((sa < 0 && sb > 0) || (sa > 0 && sb < 0)) {
      const double t = sa / (sa - sb);
      outp.push_back({a.x + (b.x - a.x) * t, a.z + (b.z - a.z) * t});
    }
  }
  return outp;
}
// :144
inline Ring clipBox(const Ring& ring, const Frame& f, double x0, double x1, double z0, double z1) {
  return clip(clip(clip(clip(ring, f, x1, 0, 1, 0), f, x0, 0, -1, 0), f, 0, z1, 0, 1), f, 0, z0, 0, -1);
}
// :148
inline Ring straighten(const Ring& ring0) {
  Ring r;
  for (size_t i = 0; i < ring0.size(); i++) {
    const P2 b = ring0[i], a = ring0[(i + ring0.size() - 1) % ring0.size()], c = ring0[(i + 1) % ring0.size()];
    const double l1 = jsOr1(hyp(b.x - a.x, b.z - a.z));
    const double l2 = jsOr1(hyp(c.x - b.x, c.z - b.z));
    if (std::fabs(((b.x - a.x) * (c.z - b.z) - (b.z - a.z) * (c.x - b.x)) / (l1 * l2)) > 0.08) r.push_back(b);
  }
  return r;
}
// :162
inline Ring roundRing(const Ring& ring0, double r, int seg = 4, const std::function<bool(const P2&)>* only = nullptr) {
  const Ring ring = straighten(ring0);
  const int n = (int)ring.size();
  Ring outp;
  for (int i = 0; i < n; i++) {
    const P2 a = ring[(i + n - 1) % n], b = ring[i], c = ring[(i + 1) % n];
    const double l1 = hyp(b.x - a.x, b.z - a.z), l2 = hyp(c.x - b.x, c.z - b.z);
    const P2 u1{(b.x - a.x) / l1, (b.z - a.z) / l1}, u2{(c.x - b.x) / l2, (c.z - b.z) / l2};
    const double cross = u1.x * u2.z - u1.z * u2.x;
    const double turn = jsAcos(jsMax(-1, jsMin(1, u1.x * u2.x + u1.z * u2.z)));
    const double t = r * jsTan(turn / 2);
    if (cross <= 0.2 || t > l1 * 0.48 || t > l2 * 0.48 || (only && !(*only)(b))) { outp.push_back(b); continue; }
    const P2 p0{b.x - u1.x * t, b.z - u1.z * t};
    const double cx = p0.x - u1.z * r, cz = p0.z + u1.x * r;
    const double a0 = jsAtan2(p0.z - cz, p0.x - cx);
    for (int k = 0; k <= seg; k++) {
      const double ang = a0 + (turn * k) / seg;
      outp.push_back({cx + jsCos(ang) * r, cz + jsSin(ang) * r});
    }
  }
  return outp;
}
// :192
inline void mass(MeshBuilder& out, const Ring& ring, double height, const TowerSpec& s) {
  if (ring.size() < 3) return;
  Fit f; f.hx = 1; f.hz = 1; f.height = height; f.ring = ring;
  TowerSpec s2 = s; s2.height = height;
  tower(out, f, s2);
}
// :198
inline void raised(MeshBuilder& out, double dy, const std::function<void()>& draw) {
  const size_t from = out.positions.size();
  draw();
  for (size_t i = from + 1; i < out.positions.size(); i += 3) out.positions[i] += dy;
}
// :205
inline void gbox(MeshBuilder& out, const Frame& f, double x0, double x1, double z0, double z1, double y0, double y1, const Rgb& c, double tag = 0) {
  auto P = [&](double x, double y, double z) -> V3 { const P2 p = f.at(x, z); return {p.x, y, p.z}; };
  auto N = [&](double x, double z) -> V3 { const P2 d = f.dir(x, z); return {d.x, 0, d.z}; };
  out.quad({P(x0, y0, z0), P(x1, y0, z0), P(x1, y1, z0), P(x0, y1, z0)}, N(0, -1), UVQ, c, tag);
  out.quad({P(x1, y0, z1), P(x0, y0, z1), P(x0, y1, z1), P(x1, y1, z1)}, N(0, 1), UVQ, c, tag);
  out.quad({P(x0, y0, z1), P(x0, y0, z0), P(x0, y1, z0), P(x0, y1, z1)}, N(-1, 0), UVQ, c, tag);
  out.quad({P(x1, y0, z0), P(x1, y0, z1), P(x1, y1, z1), P(x1, y1, z0)}, N(1, 0), UVQ, c, tag);
  out.quad({P(x0, y1, z0), P(x1, y1, z0), P(x1, y1, z1), P(x0, y1, z1)}, {0, 1, 0}, UVQ, c, tag);
  out.quad({P(x0, y0, z1), P(x1, y0, z1), P(x1, y0, z0), P(x0, y0, z0)}, {0, -1, 0}, UVQ, c, tag);
}
// :218
inline void gcol(MeshBuilder& out, const Frame& f, double x, double z, double y0, double y1, double r, const Rgb& c, int sides = 8, double r1 = -1, double tag = 0) {
  const P2 p = f.at(x, z);
  prism(out, p.x, p.z, y0, y1, r, sides, c, tag, r1);
}
// :224
inline void gstrut(MeshBuilder& out, const Frame& f, const V3& a, const V3& b, double w, double h, const Rgb& c) {
  const P2 A = f.at(a[0], a[2]), B = f.at(b[0], b[2]);
  strut(out, {A.x, a[1], A.z}, {B.x, b[1], B.z}, w, h, c);
}
// :255
inline double lettersWidth(const std::string& text, double h) { return (h / 7) * (6 * (double)text.size() - 1); }
// :241 letters(): words on a wall, a flat sign
inline void letters(MeshBuilder& out, const Frame& f, const std::string& text, double x, double z, double ux, double uz, double nx, double nz, double y, double h, const Rgb& c, bool vertical = false, double depth = 0.25, double tag = LIT) {
  const double px = h / 7;  // :243
  const P2 n = f.dir(nx, nz);  // :244
  double len = 0;  // :245 [...text].length, code points
  for (const unsigned char ch : text) if ((ch & 0xC0) != 0x80) len++;
  const double w = vertical ? px * 5 : lettersWidth(text, h);  // :246
  const P2 mid = f.at(x + ux * (vertical ? 0 : w / 2) + nx * jsMin(depth, 0.1), z + uz * (vertical ? 0 : w / 2) + nz * jsMin(depth, 0.1));  // :247
  const double cy = vertical ? y + (len * h * 1.25) / 2 + h * 0.6 : y + h / 2;  // :248
  SignSpec ss; ss.type = "flat"; ss.text = text; ss.h = vertical ? h * 0.9 : h; if (!vertical) ss.w = w; ss.face = "grotesque"; ss.weight = "bold"; ss.colour = c;  // :249
  ss.lit = (tag == LIT || tag == EMIT) ? "self" : "none"; ss.vertical = vertical;
  sign(out, ss, signPoint(mid.x, cy, mid.z, jsAtan2(n.x, n.z)));
}
// :258
inline void wallText(MeshBuilder& out, const Frame& f, const std::string& text, double cx, double cz, double nx, double nz, double y, double h, const Rgb& c, double depth = 0.25, double tag = LIT) {
  const double ux = -nz, uz = nx;
  const double w = lettersWidth(text, h);
  letters(out, f, text, cx - ux * w / 2, cz - uz * w / 2, ux, uz, nx, nz, y, h, c, false, depth, tag);
}
// :266
inline Frame ownFrame(const Ring& ring) { Frame f; f.ring = ring; f.at = [](double x, double z) -> P2 { return {x, z}; }; f.dir = f.at; return f; }
// :269
struct Edge { P2 a, b; double L; P2 m, n, t; };
inline std::vector<Edge> edgesOf(const Ring& ring) {
  std::vector<Edge> es;
  for (size_t i = 0; i < ring.size(); i++) {
    const P2 a = ring[i], b = ring[(i + 1) % ring.size()];
    const double L = jsOr1(hyp(b.x - a.x, b.z - a.z));
    const P2 t{(b.x - a.x) / L, (b.z - a.z) / L};
    es.push_back({a, b, L, {(a.x + b.x) / 2, (a.z + b.z) / 2}, {t.z, -t.x}, t});
  }
  return es;
}
// :279
inline void edgeText(MeshBuilder& out, const Ring& ring, const std::string& text, double y, double h, const Rgb& c, int count = 2, double at = 0.5, double depth = 0.05) {
  const Frame f = ownFrame(ring);
  std::vector<Edge> es = edgesOf(ring);
  std::stable_sort(es.begin(), es.end(), [](const Edge& p, const Edge& q) { return (q.L - p.L) < 0; });
  if ((int)es.size() > count) es.resize(count);
  for (const Edge& e : es) {
    if (lettersWidth(text, h) > e.L * 0.9) continue;
    const double cx = e.a.x + (e.b.x - e.a.x) * at, cz = e.a.z + (e.b.z - e.a.z) * at;
    wallText(out, f, text, cx + e.n.x * 0.15, cz + e.n.z * 0.15, e.n.x, e.n.z, y, h, c, depth);
  }
}
// :294
inline void cornerPiers(MeshBuilder& out, const Ring& ring0, double w, double y0, double y1, const Rgb& c, double proud = 0.3, const char* material = "concrete") {
  const Ring ring = straighten(ring0);
  const int n = (int)ring.size();
  for (int i = 0; i < n; i++) {
    const P2 a = ring[(i + n - 1) % n], b = ring[i], d = ring[(i + 1) % n];
    const double l1 = hyp(b.x - a.x, b.z - a.z), l2 = hyp(d.x - b.x, d.z - b.z);
    if (l1 < w * 2 || l2 < w * 2) continue;
    const P2 u1{(b.x - a.x) / l1, (b.z - a.z) / l1}, u2{(d.x - b.x) / l2, (d.z - b.z) / l2};
    if (u1.x * u2.z - u1.z * u2.x < 0.85) continue;
    const Ring ring4 = {{b.x - u1.x * w, b.z - u1.z * w}, b, {b.x + u2.x * w, b.z + u2.z * w}, {b.x - u1.x * w + u2.x * w, b.z - u1.z * w + u2.z * w}};
    const Ring grown = insetRing(ring4, -proud);
    raised(out, y0, [&] {
      TowerFace tf; tf.kind = FaceKind::blank; tf.material = material; tf.wall = c;
      TowerSpec sp; sp.height = y1 - y0; Tier t; t.to = 1; t.face = tf; sp.tiers = {t}; sp.roof = c;
      mass(out, grown, y1 - y0, sp);
    });
  }
}
// :315
inline void gables(MeshBuilder& out, const Ring& ring, double y, double h, double pitch, const Rgb& c) {
  for (const Edge& e : edgesOf(ring)) {
    const double k = std::floor(e.L / pitch);
    if (k < 1) continue;
    const double step = e.L / k;
    for (int i = 0; i < k; i++) {
      const double u = step * (i + 0.5);
      const double w = jsMin(step * 0.42, 2.2);
      auto P = [&](double uu, double yy, double o) -> V3 { return {e.a.x + e.t.x * uu + e.n.x * o, yy, e.a.z + e.t.z * uu + e.n.z * o}; };
      const V3 apex = P(u, y + h, 0.02);
      out.quad({P(u - w, y, 0.02), P(u + w, y, 0.02), apex, apex}, {e.n.x, 0, e.n.z}, UVQ, c, 0);
      auto back = [&](double uu, double yy) -> V3 { return P(uu, yy, -0.8); };
      out.quad({P(u - w, y, 0.02), apex, back(u, y + h), back(u - w, y)}, {e.n.x * 0.5 - e.t.x * 0.8, 0.4, e.n.z * 0.5 - e.t.z * 0.8}, UVQ, c, 0);
      out.quad({apex, P(u + w, y, 0.02), back(u + w, y), back(u, y + h)}, {e.n.x * 0.5 + e.t.x * 0.8, 0.4, e.n.z * 0.5 + e.t.z * 0.8}, UVQ, c, 0);
    }
  }
}
// :338
inline void diamonds(MeshBuilder& out, const Ring& ring, double y0, double y1, double w, double h, const Rgb& c) {
  for (const Edge& e : edgesOf(ring)) {
    auto P = [&](double u, double y) -> V3 { return {e.a.x + e.t.x * u + e.n.x * 0.04, y, e.a.z + e.t.z * u + e.n.z * 0.04}; };
    const V3 n{e.n.x, 0, e.n.z};
    for (int j = 0; y0 + j * h < y1; j++) {
      for (int i = 0; i * w < e.L; i++) {
        if ((i + j) % 2 == 1) continue;
        const double u = i * w + (j % 2) * w / 2;
        const double y = y0 + j * h;
        if (u - w / 2 < 0 || u + w / 2 > e.L || y - h / 2 < y0 || y + h / 2 > y1) continue;
        out.quad({P(u - w / 2, y), P(u, y - h / 2), P(u + w / 2, y), P(u, y + h / 2)}, n, UVQ, c, surfaceTag("granite"));
      }
    }
  }
}
// :357
inline void wallStar(MeshBuilder& out, const Frame& f, double cx, double cz, double nx, double nz, double y, double r, const Rgb& c, double o = 0.3, double tag = LIT) {
  const double ux = -nz, uz = nx;
  auto P = [&](double a, double rr) -> V3 { const P2 p = f.at(cx + ux * jsSin(a) * rr + nx * o, cz + uz * jsSin(a) * rr + nz * o); return {p.x, y + jsCos(a) * rr, p.z}; };
  const P2 d = f.dir(nx, nz);
  const V3 C = [&]() -> V3 { const P2 p = f.at(cx + nx * o, cz + nz * o); return {p.x, y, p.z}; }();
  for (int k = 0; k < 5; k++) {
    const double a = ((double)k / 5) * M_PI * 2;
    out.quad({C, P(a - M_PI / 5, r * 0.4), P(a, r), P(a + M_PI / 5, r * 0.4)}, {d.x, 0, d.z}, UVQ, c, tag);
  }
}
// :564
inline Ring shrinkRing(const Ring& r, double d) {
  double a = 0;
  for (size_t i = 0; i < r.size(); i++) { const size_t j = (i + 1) % r.size(); a += r[i].x * r[j].z - r[j].x * r[i].z; }
  return offsetRing(r, a > 0 ? -d : d);
}

// a TowerFace in one line (glass: optional)
inline TowerFace F(FaceKind kind, const char* material, Rgb wall, std::optional<Rgb> glass = std::nullopt, double pitch = NAN, double solid = NAN, double floor = NAN) {
  TowerFace f; f.kind = kind; f.material = material ? material : ""; f.wall = wall; f.glass = glass;
  if (!std::isnan(pitch)) f.pitch = pitch;
  if (!std::isnan(solid)) f.solid = solid;
  if (!std::isnan(floor)) f.floor = floor;
  return f;
}
inline Tier T(double to, const TowerFace& f) { Tier t; t.to = to; t.face = f; return t; }
inline Tier Tc(double to, const TowerFace& f, double cd, std::optional<double> ch = std::nullopt, std::optional<Rgb> cc = std::nullopt) { Tier t = T(to, f); t.cornice = TierCornice{cd, ch, cc}; return t; }
inline Crown parapet(double h, const Rgb& c) { Crown cr; cr.kind = "parapet"; cr.height = h; cr.colour = c; return cr; }

// ---- union-square.ts:393 westinStFrancis
inline void westinStFrancis(MeshBuilder& out, const Fit& fit) {
  const Ring ring0 = towerRing(fit);
  const P2 c0 = centroidOf(ring0);
  Frame f;
  f.ring = ring0;
  f.at = [=](double x, double z) -> P2 { return {c0.x + z, c0.z - x}; };
  f.dir = [](double x, double z) -> P2 { return {z, -x}; };
  double faceX = -INFINITY, faceZ = -INFINITY;
  for (const P2& p : ring0) faceX = jsMax(faceX, c0.z - p.z);
  for (const P2& p : ring0) faceZ = jsMax(faceZ, p.x - c0.x);
  const double H = fit.height > 40 && fit.height < 80 ? fit.height : 60;
  const Rgb STONE{0.5, 0.46, 0.41};
  const TowerFace shaft = F(FaceKind::punched, "ashlar", STONE, DARK_GLASS, 2.7, 0.55, 3.7);
  const double baseH = 15;
  TowerFace ground = F(FaceKind::punched, "ashlar", {0.6, 0.55, 0.48}, Rgb{0.3, 0.22, 0.16}, 5, 0.45, 5); ground.arched = true;
  TowerSpec wing;  // :413
  wing.height = H;
  { TowerFace s2 = shaft; s2.solid = 0.62; s2.floor = 3.4;
    TowerFace cop; cop.kind = FaceKind::blank; cop.material = "copper"; cop.wall = COPPER_GREEN;
    wing.tiers = {Tc(H - 9, shaft, 0.6, 0.5), T(H - 1.6, s2), Tc(H, cop, 1.5, 1.1, COPPER_GREEN)}; }
  wing.roof = Rgb{0.4, 0.38, 0.36};
  { TowerSpec b; b.height = baseH; b.tiers = {T(6, ground), Tc(baseH, shaft, 0.7, 0.7)}; b.roof = Rgb{0.4, 0.38, 0.36}; mass(out, f.ring, baseH, b); }  // :423
  const double back = 12;
  const Ring rear = clip(f.ring, f, back, 0, 1, 0);
  auto up = [&](const Ring& ring) {  // :434
    raised(out, baseH, [&] { TowerSpec w = wing; for (Tier& t : w.tiers) t.to = t.to - baseH; mass(out, ring, H - baseH, w); });
  };
  up(shrinkRing(rear, 0.25));
  const std::vector<double> cuts = {-43, -15.5, -7.5, 12.5, 20.5, 42};  // :439-440
  for (size_t k = 0; k < cuts.size(); k += 2) up(clipBox(f.ring, f, back - 1, 60, cuts[k], cuts[k + 1]));
  auto street = [&](double x, double z) -> double { const P2 p = f.at(x, z); return jsMax(0, fit.groundAt ? fit.groundAt(p.x, p.z) : 0); };  // :452
  const Ring footprint = towerRing(fit);
  auto onWall = [&](double x, double z) -> bool {  // :454
    const P2 p = f.at(x, z);
    bool c = false;
    for (size_t i = 0, j = footprint.size() - 1; i < footprint.size(); j = i++) {
      const P2 a = footprint[i], b = footprint[j];
      if ((a.z > p.z) != (b.z > p.z) && p.x < ((b.x - a.x) * (p.z - a.z)) / (b.z - a.z) + a.x) c = !c;
    }
    return c;
  };
  const Rgb STONE_LIGHT{0.7, 0.66, 0.58};
  const double ashlar = surfaceTag("ashlar");
  const double cz0 = -7, cz1 = 12.5;
  const double g0 = street(faceX, (cz0 + cz1) / 2);
  const double cx = faceX + 2.2;
  const int nCol = 8;
  for (int k = 0; k < nCol; k++) {  // :470
    const double z = cz0 + ((cz1 - cz0) * k) / (nCol - 1);
    gbox(out, f, cx - 0.55, cx + 0.55, z - 0.55, z + 0.55, 0, g0 + 0.8, STONE_LIGHT, ashlar);
    gcol(out, f, cx, z, g0 + 0.8, g0 + 9.2, 0.4, STONE_LIGHT, 12, 0.34, ashlar);
    gbox(out, f, cx - 0.55, cx + 0.55, z - 0.55, z + 0.55, g0 + 9.2, g0 + 9.7, STONE_LIGHT, ashlar);
  }
  gbox(out, f, faceX, cx + 0.7, cz0 - 0.9, cz1 + 0.9, g0 + 9.7, g0 + 10.9, {0.6, 0.55, 0.48}, ashlar);  // :477
  gbox(out, f, cx + 0.45, cx + 0.65, cz0 - 0.8, cz1 + 0.8, g0 + 10.9, g0 + 11.9, STONE_LIGHT, ashlar);
  for (double z = cz0 - 0.6; z <= cz1 + 0.6; z += 2.4) gbox(out, f, cx + 0.3, cx + 0.7, z - 0.2, z + 0.2, g0 + 10.9, g0 + 12.1, STONE_LIGHT, ashlar);
  gbox(out, f, faceX, cx + 0.2, cz0 + 1, cz1 - 1, g0 + 3.9, g0 + 4.2, AWNING_RED);  // :481
  gbox(out, f, cx + 0.2, cx + 0.45, cz0 + 1, cz1 - 1, g0 + 3.4, g0 + 4.2, AWNING_RED);
  const Rgb BLOOMS[5] = {{0.93, 0.85, 0.3}, {0.95, 0.5, 0.6}, {0.95, 0.95, 0.9}, {0.55, 0.35, 0.75}, {0.35, 0.6, 0.3}};
  { int k = 0; for (double z = cz0 + 1.2; z < cz1 - 1; z += 0.45, k++)
    gbox(out, f, cx + 0.45, cx + 0.6, z - 0.2, z + 0.2, g0 + 3.5 + (k % 3) * 0.2, g0 + 3.8 + (k % 3) * 0.2, BLOOMS[k % 5]); }
  const Rgb SHED{0.72, 0.16, 0.15}, DOME{0.8, 0.42, 0.4}, BAND{0.72, 0.66, 0.56};  // :489
  struct Front { std::function<std::pair<double, double>(double, double)> at; P2 out, along; double from, to; bool hasSkip; double s0, s1; };
  const std::vector<Front> fronts = {
    {[=](double u, double o) { return std::make_pair(faceX + o, u); }, f.dir(1, 0), f.dir(0, 1), -40, 40, true, cz0 - 2, cz1 + 2},
    {[=](double u, double o) { return std::make_pair(u, faceZ + o); }, f.dir(0, 1), f.dir(1, 0), faceX - 60, faceX - 2, false, 0, 0},
  };
  auto P3 = [&](const Front& fr, double u, double o, double y) -> V3 { const auto g = fr.at(u, o); const P2 q = f.at(g.first, g.second); return {q.x, y, q.z}; };  // :497
  auto streetAt = [&](const Front& fr, double u, double o) { const auto g = fr.at(u, o); return street(g.first, g.second); };
  for (const Front& fr : fronts) {
    std::vector<double> us;
    for (double u = fr.from + 2.5; u <= fr.to - 2.5; u += 5) {
      if (fr.hasSkip && u > fr.s0 && u < fr.s1) continue;
      const auto a = fr.at(u - 1.6, -1), b = fr.at(u + 1.6, -1);
      if (onWall(a.first, a.second) && onWall(b.first, b.second)) us.push_back(u);
    }
    if (us.empty()) continue;
    double top = -INFINITY;
    for (double u : us) top = jsMax(top, streetAt(fr, u, 0.5));
    const double Y = top + 6.6;
    for (double u : us) {
      const double g = streetAt(fr, u, 0.5);
      const double w = 1.5, d = 1.4, y1 = g + 4.3, y0 = g + 3.6;
      out.quad({P3(fr, u - w, 0.02, y1), P3(fr, u + w, 0.02, y1), P3(fr, u + w, d, y0), P3(fr, u - w, d, y0)}, {fr.out.x * 0.5, 1, fr.out.z * 0.5}, UVQ, SHED, 0);
      out.quad({P3(fr, u - w, d, y0), P3(fr, u + w, d, y0), P3(fr, u + w, d, y0 - 0.3), P3(fr, u - w, d, y0 - 0.3)}, {fr.out.x, 0, fr.out.z}, UVQ, SHED, 0);
      for (int s : {-1, 1})
        out.quad({P3(fr, u + s * w, 0.02, y1), P3(fr, u + s * w, d, y0), P3(fr, u + s * w, d, y0 - 0.3), P3(fr, u + s * w, 0.02, y0 - 0.3)}, {fr.along.x * s, 0, fr.along.z * s}, UVQ, SHED, 0);
      const double R = 1.25, D = 1.05; const int nT = 8, nP = 4;
      for (int a = 0; a < nT; a++) {
        for (int b = 0; b < nP; b++) {
          auto pt = [&](int ia, int ib) -> V3 {
            const double th = (M_PI * ia) / nT, ph = (M_PI / 2) * ((double)ib / nP);
            return P3(fr, u + R * jsCos(th) * jsCos(ph), 0.03 + D * jsSin(ph), Y + R * jsSin(th) * jsCos(ph));
          };
          const double th = (M_PI * (a + 0.5)) / nT, ph = (M_PI / 2) * ((b + 0.5) / nP);
          const V3 n{fr.along.x * jsCos(th) * jsCos(ph) + fr.out.x * jsSin(ph), jsSin(th) * jsCos(ph), fr.along.z * jsCos(th) * jsCos(ph) + fr.out.z * jsSin(ph)};
          out.quad({pt(a, b), pt(a + 1, b), pt(a + 1, b + 1), pt(a, b + 1)}, n, UVQ, DOME, 0);
        }
      }
      out.quad({P3(fr, u - R, D * 0.98, Y - 0.25), P3(fr, u + R, D * 0.98, Y - 0.25), P3(fr, u + R, D * 0.98, Y), P3(fr, u - R, D * 0.98, Y)}, {fr.out.x, 0, fr.out.z}, UVQ, BAND, 0);
      out.quad({P3(fr, u - 1.0, 0.06, g + 4.4), P3(fr, u + 1.0, 0.06, g + 4.4), P3(fr, u + 1.0, 0.06, Y), P3(fr, u - 1.0, 0.06, Y)}, {fr.out.x, 0, fr.out.z}, UVQ, Rgb{0.2, 0.18, 0.17}, 0);
    }
  }
}

// ---- union-square.ts:547 macys
inline const std::vector<double>& MACYS_REF() { static const std::vector<double> r = {50.2, 41.5, -51.6, 41.0, -51.6, 14.3, -51.5, -0.7, -49.6, -0.7, -49.5, -12.0, -49.4, -19.6, -49.2, -42.0, 9.5, -41.6, 50.9, -41.4}; return r; }
const Rgb WHITE{0.95, 0.95, 0.94};  // :549
inline void macys(MeshBuilder& out, const Fit& fit) {
  const Frame f = gridFrame(fit, MACYS_REF(), 0, 1);
  const double H = fit.height > 30 && fit.height < 70 ? fit.height : 45;
  const Rgb MARBLE{0.94, 0.93, 0.9}, CREAM{0.8, 0.76, 0.68}, GREY_STONE{0.66, 0.65, 0.62};
  const TowerFace shops = F(FaceKind::curtain, nullptr, {0.2, 0.2, 0.21}, Rgb{0.16, 0.18, 0.2}, 4, NAN, 6);
  auto canopyBase = [&](double h, const TowerFace& fc, std::optional<BaseSpec::Canopy> cn) { BaseSpec b; b.height = h; b.face = fc; b.canopy = cn; return b; };
  {  // :582
    TowerSpec s; s.height = H - 3; s.base = canopyBase(6, shops, BaseSpec::Canopy{1.2, Rgb{0.3, 0.29, 0.28}});
    s.tiers = {Tc(1, F(FaceKind::punched, "ashlar", CREAM, DARK_GLASS, 3.4, 0.55, 4.8), 0.5, 0.6)};
    s.roof = Rgb{0.5, 0.49, 0.47}; s.crown = parapet(1, CREAM); s.penthouse = 2;
    mass(out, shrinkRing(clip(f.ring, f, 0, 0.5, 0, 1), 0.25), H - 3, s);
  }
  {  // :591
    TowerSpec s; s.height = H + 1; s.base = canopyBase(5.5, shops, std::nullopt);
    s.tiers = {T(1, F(FaceKind::punched, "ashlar", MARBLE, Rgb{0.14, 0.15, 0.17}, 4.8, 0.64, 4.3))};
    s.roof = Rgb{0.6, 0.6, 0.58}; s.crown = parapet(1.4, MARBLE);
    mass(out, clipBox(f.ring, f, 12, 70, 0, 60), H + 1, s);
  }
  wallText(out, f, "macy's", 33, 41.95, 0, 1, H - 1.1, 2.1, {0.24, 0.24, 0.26}, 0.1, 0);  // :600
  const double G = 36, gz = 41.2;
  {  // :604
    TowerSpec s; s.height = G; s.base = canopyBase(6, shops, BaseSpec::Canopy{1.5, Rgb{0.35, 0.36, 0.38}});
    s.tiers = {T(1, F(FaceKind::curtain, "metal", {0.66, 0.68, 0.7}, Rgb{0.62, 0.67, 0.71}, 3.2, NAN, 4.3))};
    s.roof = Rgb{0.5, 0.5, 0.5}; s.crown = parapet(1.2, Rgb{0.6, 0.62, 0.64});
    mass(out, clipBox(f.ring, f, -70, 12, 0.5, 60), G, s);
  }
  gbox(out, f, -51.6, -44, gz - 0.2, gz + 0.5, 6, G + 1.2, GREY_STONE, surfaceTag("granite"));  // :617
  gbox(out, f, 4.5, 12, gz - 0.2, gz + 0.5, 6, G + 1.2, GREY_STONE, surfaceTag("granite"));
  for (double x : {-47.8, 8.25}) for (double y : {G - 9, G - 18}) gbox(out, f, x - 1.6, x + 1.6, gz + 0.5, gz + 0.62, y, y + 3.2, {0.42, 0.42, 0.42}, surfaceTag("granite"));
  const double bx0 = -23, bx1 = -9, BOW = 1.8;  // :621
  for (int k = 0; k < 7; k++) {
    const double xa = bx0 + ((bx1 - bx0) * k) / 7, xb = bx0 + ((bx1 - bx0) * (k + 1)) / 7;
    const double d = 0.3 + BOW * jsSin((M_PI * (k + 0.5)) / 7);
    gbox(out, f, xa, xb, gz, gz + d, 7.5, G - 1, {0.64, 0.69, 0.73}, surfaceTag("glass"));
    for (double y = 7.5 + 4.3; y < G - 1; y += 4.3) gbox(out, f, xa, xb, gz + d, gz + d + 0.12, y - 0.15, y + 0.15, {0.62, 0.64, 0.66});
  }
  gbox(out, f, bx0 - 0.5, bx1 + 0.5, gz, gz + 2.2, 6, 7.5, GREY_STONE, surfaceTag("granite"));
  wallText(out, f, "macy's", (bx0 + bx1) / 2, gz + BOW + 0.45, 0, 1, G - 3.6, 2.2, WHITE, 0.1);
  wallText(out, f, "macy's", (bx0 + bx1) / 2, gz + 2.3, 0, 1, 6.4, 0.8, WHITE, 0.05);
  for (double x : {-21.0, -16.0, -11.0}) gcol(out, f, x, 36, G, G + 9, 0.08, {0.8, 0.8, 0.8}, 4);
  const double bx = 38, bz = -41.6;  // :636
  gbox(out, f, bx - 0.25, bx + 0.25, bz - 3.2, bz, 9, 27, {0.28, 0.2, 0.16}, surfaceTag("metal"));
  for (int s : {-1, 1}) letters(out, f, "MACY*S", bx + s * 0.25, bz - 1.6, 0, s, s, 0, 9.6, 2.1, WHITE, true, 0.12);
}

// ---- union-square.ts:643 fourFiftySutter
inline const std::vector<double>& SUTTER450_REF() { static const std::vector<double> r = {-20.2, -23.7, -17.6, -23.7, 18.8, -23.9, 21.1, -23.9, 21.0, 2.4, 21.0, 5.9, 20.9, 17.5, 20.9, 21.5, 3.4, 21.6, 3.4, 25.4, -20.3, 25.4, -20.3, 17.2, -20.2, -2.5}; return r; }
inline void fourFiftySutter(MeshBuilder& out, const Fit& fit) {  // :652
  const Frame f = gridFrame(fit, SUTTER450_REF(), 0, -1);
  const double H = fit.height > 70 && fit.height < 140 ? fit.height : 105;
  const Rgb TC{0.86, 0.78, 0.69};
  const Ring ring = sf_union_square_ts::roundRing(f.ring, 5, 5);
  TowerFace shaft = F(FaceKind::fins, "terracotta", TC, Rgb{0.34, 0.35, 0.37}, 2.35, 0.56, 3.4); shaft.depth = 0.32;
  auto s = [&](double h) {
    TowerSpec sp; sp.height = h;
    BaseSpec b; b.height = 7.5; b.face = F(FaceKind::punched, "terracotta", {0.74, 0.67, 0.6}, Rgb{0.2, 0.2, 0.2}, 3.2, 0.4, 7.5); sp.base = b;
    sp.tiers = {T(1, shaft)}; sp.roof = Rgb{0.62, 0.58, 0.54}; sp.crown = parapet(1.2, TC);
    return sp;
  };
  mass(out, clip(ring, f, 3.4, 0, 1, 0), H - 4, s(H - 4));
  mass(out, clip(ring, f, 3.4, 0, -1, 0), H - 14, s(H - 14));
  const Ring top = clipBox(f.ring, f, -12, 0, -6, 12);
  raised(out, H - 4, [&] {
    TowerFace sh = shaft; sh.pitch = 1.8;
    TowerSpec sp; sp.height = 7; sp.tiers = {T(1, sh)}; sp.roof = Rgb{0.62, 0.58, 0.54}; sp.crown = parapet(0.8, TC);
    mass(out, top, 7, sp);
  });
}

// ---- :678 grandHyatt
inline void grandHyatt(MeshBuilder& out, const Fit& fit) {
  const double H = fit.height > 60 && fit.height < 140 ? fit.height : 94;
  const Rgb CREAM{0.87, 0.84, 0.77};
  const Ring ring = towerRing(fit);
  TowerSpec sp; sp.height = H;
  BaseSpec b; b.height = 9; b.face = F(FaceKind::curtain, nullptr, {0.3, 0.3, 0.31}, Rgb{0.2, 0.23, 0.25}, 3, NAN, 4.5); b.canopy = BaseSpec::Canopy{2.5, CREAM}; sp.base = b;
  TowerFace f1 = F(FaceKind::fins, "concrete", CREAM, Rgb{0.16, 0.17, 0.18}, 1.5, 0.3, 3.5); f1.depth = 0.1;
  Tier t1 = T(H, f1); t1.inset = 0.8;
  sp.tiers = {T(H - 7, F(FaceKind::bands, "concrete", CREAM, Rgb{0.42, 0.5, 0.52}, NAN, 0.42, 2.75)), t1};
  sp.roof = Rgb{0.6, 0.58, 0.55}; sp.penthouse = 1;
  tower(out, fit, sp);
  cornerPiers(out, ring, 4.5, 9, H + 4, CREAM, 0.35);
  edgeText(out, ring, "GRAND HYATT", 6, 1.1, {0.7, 0.12, 0.12}, 1, 0.8);
}

// ---- :702 marriottUnionSquare
inline void marriottUnionSquare(MeshBuilder& out, const Fit& fit) {
  const double H = fit.height > 60 && fit.height < 140 ? fit.height : 95;
  const Ring ring = towerRing(fit);
  TowerSpec sp; sp.height = H;
  BaseSpec b; b.height = 5.5; b.face = F(FaceKind::curtain, nullptr, {0.78, 0.78, 0.77}, Rgb{0.2, 0.24, 0.26}, 2.4, NAN, 5.5); sp.base = b;
  sp.tiers = {Tc(14, F(FaceKind::blank, "concrete", {0.8, 0.8, 0.79}), 0.6, 0.5, Rgb{0.86, 0.86, 0.85}), T(1, F(FaceKind::bands, "concrete", {0.72, 0.66, 0.56}, Rgb{0.2, 0.21, 0.22}, NAN, 0.5, 2.9))};
  sp.roof = Rgb{0.62, 0.62, 0.6}; sp.crown = parapet(1.5, Rgb{0.9, 0.9, 0.89}); sp.penthouse = 1;
  tower(out, fit, sp);
  cornerPiers(out, ring, 3, 14, H, {0.9, 0.9, 0.89}, 0.4, "concrete");
  edgeText(out, ring, "MARRIOTT", 9.4, 2.4, {0.72, 0.1, 0.12}, 4, 0.5);
}

// ---- :746 beaconGrand
inline void beaconGrand(MeshBuilder& out, const Fit& fit) {
  const double H = fit.height > 45 && fit.height < 90 ? fit.height : 62;
  const Rgb BRICK{0.72, 0.64, 0.53}, CREAM{0.86, 0.82, 0.73};
  const double main = H - 9;
  Fit fm = fit; fm.height = main;
  TowerSpec sp; sp.height = main;
  BaseSpec b; b.height = 4.5; b.face = F(FaceKind::curtain, nullptr, {0.14, 0.13, 0.13}, Rgb{0.22, 0.2, 0.18}, 3, NAN, 4.5); b.canopy = BaseSpec::Canopy{1.4, Rgb{0.12, 0.12, 0.12}}; sp.base = b;
  TowerFace t0 = F(FaceKind::punched, "terracotta", CREAM, Rgb{0.22, 0.22, 0.22}, 2.6, 0.5, 4.2); t0.arched = true;
  sp.tiers = {Tc(13, t0, 0.4, 0.5), Tc(1, F(FaceKind::punched, "brick", BRICK, Rgb{0.2, 0.21, 0.23}, 2.2, 0.55, 3), 0.35, 0.6, CREAM)};
  sp.roof = Rgb{0.5, 0.46, 0.42};
  tower(out, fm, sp);
  const Ring r1 = insetRing(towerRing(fit), 4);
  raised(out, main, [&] { TowerSpec s; s.height = 4; s.tiers = {T(1, F(FaceKind::curtain, nullptr, CREAM, Rgb{0.28, 0.3, 0.3}, 3, NAN, 4))}; s.roof = CREAM; mass(out, r1, 4, s); });
  const Ring r2 = insetRing(r1, 0.6);
  raised(out, main + 4, [&] { TowerFace a = F(FaceKind::punched, "brick", BRICK, Rgb{0.18, 0.18, 0.2}, 3.2, 0.7, 5); a.arched = true;
    TowerSpec s; s.height = 5; s.tiers = {T(1, a)}; s.roof = Rgb{0.55, 0.3, 0.25}; mass(out, r2, 5, s); });
  gables(out, r2, main + 9, 3.2, 6.5, CREAM);
  const P2 c = centroidOf(r2);
  prism(out, c.x, c.z, main + 9, main + 16, 0.08, 4, {0.3, 0.3, 0.3}, 0);
  const Rgb gold{0.85, 0.66, 0.2};
  const Frame own = ownFrame(r2);
  const double NZ[4][2] = {{0, 1}, {0, -1}, {1, 0}, {-1, 0}};
  for (const auto& n : NZ) wallStar(out, own, c.x, c.z, n[0], n[1], main + 15, 2.2, gold, 0.02, surfaceTag("metal"));
}

// ---- :781 jwMarriott
inline void jwMarriott(MeshBuilder& out, const Fit& fit) {
  const double H = fit.height > 50 && fit.height < 100 ? fit.height : 73;
  const Rgb BRICK{0.55, 0.31, 0.24}, STONE{0.84, 0.81, 0.74};
  const Ring ring = sf_union_square_ts::roundRing(towerRing(fit), 3, 3);
  TowerSpec sp; sp.height = H;
  BaseSpec b; b.height = 7.5; b.face = F(FaceKind::punched, "concrete", {0.74, 0.72, 0.68}, Rgb{0.18, 0.2, 0.22}, 5, 0.3, 7.5); b.canopy = BaseSpec::Canopy{2.4, Rgb{0.28, 0.3, 0.68}}; sp.base = b;
  TowerFace t1 = F(FaceKind::punched, "brick", BRICK, Rgb{0.16, 0.17, 0.19}, 2.3, 0.45, 6); t1.arched = true;
  TowerFace t2 = F(FaceKind::punched, "brick", BRICK, Rgb{0.2, 0.21, 0.23}, 3.3, 0.35, 2.95); t2.arched = true;
  sp.tiers = {Tc(11, F(FaceKind::blank, "ashlar", STONE), 0.3, 0.4), Tc(17, t1, 0.35, 0.5, STONE), T(H - 1.5, t2), Tc(H, F(FaceKind::blank, "ashlar", STONE), 0.6, 0.6, STONE)};
  sp.roof = Rgb{0.5, 0.48, 0.46}; sp.penthouse = 1;
  mass(out, ring, H, sp);
}

// ---- :801 chancellorHotel
inline void chancellorHotel(MeshBuilder& out, const Fit& fit) {
  static const std::vector<double> REF = {-12.7, 8.2, -12.7, 4.0, -12.5, -8.4, 12.7, -8.2, 12.5, 8.4};
  const Frame f = gridFrame(fit, REF, 1, 0);
  const double H = fit.height > 35 && fit.height < 70 ? fit.height : 52;
  const Rgb BUFF{0.74, 0.62, 0.45}, TC{0.86, 0.8, 0.68};
  { TowerSpec s; s.height = H; s.tiers = {T(1, F(FaceKind::punched, "stucco", {0.83, 0.79, 0.71}, Rgb{0.2, 0.21, 0.23}, 3.6, 0.72, 3.2))}; s.roof = Rgb{0.5, 0.48, 0.46}; mass(out, f.ring, H, s); }
  const P2 a = f.at(12.75, -8.35), b = f.at(12.75, 8.45);
  const Ring front = {a, b};
  faceBand(out, front, 0, 4.5, F(FaceKind::curtain, nullptr, {0.2, 0.2, 0.2}, Rgb{0.18, 0.2, 0.2}, 2.5, NAN, 4.5));
  faceBand(out, front, 4.5, H - 11, F(FaceKind::punched, "brick", BUFF, Rgb{0.2, 0.21, 0.23}, 1.6, 0.42, 3.2));
  { TowerFace t = F(FaceKind::punched, "terracotta", TC, Rgb{0.2, 0.21, 0.23}, 3.2, 0.5, 3.2); t.arched = true; faceBand(out, front, H - 11, H - 1.4, t); }
  gbox(out, f, 9.5, 14.4, -10, 10, H - 1.4, H, TC, surfaceTag("terracotta"));
  gbox(out, f, 9.5, 13.4, -9.3, 9.3, H - 2.4, H - 1.4, {0.7, 0.64, 0.55}, surfaceTag("terracotta"));
  gbox(out, f, 9.9, 12.2, -8.75, -8.3, 13, H - 5, {0.93, 0.92, 0.88}, surfaceTag("stucco"));
  letters(out, f, "CHANCELLOR HOTEL", 11.05, -8.75, 1, 0, 0, -1, 13.8, 1.45, {0.66, 0.15, 0.14}, true, 0.04);
}

// ---- :837 saks
inline void saks(MeshBuilder& out, const Fit& fit) {
  static const std::vector<double> REF = {-25.4, 20.7, -25.8, -10.2, -25.1, -16.0, -24.2, -17.8, -22.4, -19.4, -19.5, -20.9, -14.3, -20.9, 22.9, -20.9, 25.4, -19.7, 25.3, 20.6, 10.3, 20.7, -8.2, 20.7};
  const Frame f = gridFrame(fit, REF, 0, -1);
  const double H = fit.height > 18 && fit.height < 40 ? fit.height : 27;
  const Rgb STONE{0.83, 0.79, 0.71};
  const Ring ring = sf_union_square_ts::roundRing(f.ring, 7, 5);
  TowerSpec sp; sp.height = H;
  BaseSpec b; b.height = 5; b.face = F(FaceKind::curtain, nullptr, {0.55, 0.45, 0.25}, Rgb{0.18, 0.2, 0.21}, 3.6, NAN, 5); b.canopy = BaseSpec::Canopy{1.3, Rgb{0.1, 0.1, 0.1}}; sp.base = b;
  TowerFace t0 = F(FaceKind::fins, "ashlar", STONE, Rgb{0.8, 0.76, 0.68}, 4.2, 0.3, 4.3); t0.depth = 0.35;
  sp.tiers = {T(H - 3.2, t0), Tc(H, F(FaceKind::blank, "ashlar", STONE), 1.3, 3.2, Rgb{0.85, 0.81, 0.74})};
  sp.roof = Rgb{0.55, 0.53, 0.5};
  mass(out, ring, H, sp);
  faceBand(out, insetRing(ring, -0.02), 6.2, H - 3.2, F(FaceKind::punched, "ashlar", STONE, Rgb{0.14, 0.15, 0.17}, 4.2, 0.5, 4.3));
  wallText(out, f, "SAKS FIFTH AVENUE", 4, -22.3, 0, -1, H - 2.6, 1.9, {0.14, 0.14, 0.15}, 0.12);
}

// ---- :866 tiffany
inline void tiffany(MeshBuilder& out, const Fit& fit) {
  static const std::vector<double> REF = {-9.7, -18.4, 12.7, -18.6, 12.5, 0.1, 6.2, 0.1, 6.2, 21.8, -9.7, 21.9};
  const Frame f = gridFrame(fit, REF, 0, -1);
  const double H = fit.height > 30 && fit.height < 60 ? fit.height : 42;
  const Rgb GRANITE{0.78, 0.77, 0.76};
  TowerSpec sp; sp.height = H;
  BaseSpec b; b.height = 5.5; b.face = F(FaceKind::curtain, "granite", {0.42, 0.41, 0.4}, Rgb{0.16, 0.17, 0.18}, 4, NAN, 5.5); sp.base = b;
  sp.tiers = {T(1, F(FaceKind::punched, "granite", GRANITE, Rgb{0.13, 0.14, 0.16}, 3.1, 0.42, 3.4))};
  sp.roof = Rgb{0.55, 0.55, 0.54}; sp.crown = parapet(1.8, GRANITE);
  mass(out, f.ring, H, sp);
  gbox(out, f, -2.5, 5.5, -19.3, -18.4, 0, 8, {0.5, 0.35, 0.33}, surfaceTag("granite"));
  gbox(out, f, -0.8, 3.8, -19.35, -19.25, 0, 6.2, {0.2, 0.2, 0.21}, surfaceTag("metal"));
  wallText(out, f, "TIFFANY & CO.", 1.5, -18.6, 0, -1, H - 0.2, 1.4, {0.82, 0.83, 0.85}, 0.1);
}

// ---- :898 appleUnionSquare
inline void appleUnionSquare(MeshBuilder& out, const Fit& fit) {
  const Ring ring = straighten(towerRing(fit));
  const double H = fit.height > 10 && fit.height < 20 ? fit.height : 15;
  const Rgb PANEL{0.66, 0.67, 0.68}, GL{0.55, 0.62, 0.64};
  const std::vector<Edge> es = edgesOf(ring);
  double longest = -INFINITY;
  for (const Edge& e : es) longest = jsMax(longest, e.L);
  for (size_t i = 0; i < es.size(); i++) {
    const Edge& e = es[i];
    const bool lng = e.L > longest * 0.8;
    const std::vector<int> only = {(int)i};
    if (!lng) { faceBand(out, ring, 0, H - 1.2, F(FaceKind::curtain, "metal", {0.58, 0.59, 0.6}, PANEL, 1.6, NAN, 3.3), &only); continue; }
    faceBand(out, ring, 0, H - 1.2, F(FaceKind::curtain, "metal", {0.3, 0.31, 0.33}, GL, e.L / 4, NAN, H - 1.2), &only);
    const Frame own = ownFrame(ring);
    for (double u : {e.L * 0.25, e.L * 0.5, e.L * 0.75}) {
      const P2 c{e.a.x + e.t.x * u, e.a.z + e.t.z * u};
      gbox(out, own, c.x - 0.2, c.x + 0.2, c.z - 0.2, c.z + 0.2, 0, H - 1.2, {0.28, 0.29, 0.3}, surfaceTag("metal"));
    }
  }
  capPolygon(out, ring, 0.02, {0.8, 0.8, 0.79}, 0);
  faceBand(out, insetRing(ring, 4), 6.2, 6.8, F(FaceKind::blank, "stucco", {0.9, 0.9, 0.89}));
  capPolygon(out, insetRing(ring, 4), 6.8, {0.75, 0.66, 0.5}, 0);
  const Ring roof = insetRing(ring, -1.6);
  faceBand(out, roof, H - 1.2, H, F(FaceKind::blank, "metal", {0.88, 0.88, 0.87}));
  capPolygon(out, roof, H, {0.45, 0.46, 0.47}, surfaceTag("metal"));
  Ring under = roof; std::reverse(under.begin(), under.end());
  capPolygon(out, under, H - 1.2, {0.92, 0.92, 0.91}, 0);
}

// ---- :931 neimanMarcus
inline void neimanMarcus(MeshBuilder& out, const Fit& fit) {
  static const std::vector<double> REF = {46.6, 21.0, -46.2, 20.8, -46.2, -21.4, 31.8, -20.6, 43.6, -20.6, 46.4, -20.6, 46.4, -12.5, 46.5, -4.1, 46.5, 4.8, 46.5, 12.8};
  const Frame f = gridFrame(fit, REF, 0, 1);
  const double H = fit.height > 18 && fit.height < 45 ? fit.height : 28;
  const Rgb PINK{0.6, 0.45, 0.44}, PALE{0.74, 0.66, 0.62};
  const double cut = 15;
  const Ring body = clip(f.ring, f, -46.2 + cut / 2, 20.8 - cut / 2, -1, 1);
  { TowerSpec s; s.height = H; s.tiers = {T(1, F(FaceKind::blank, "granite", PINK))}; s.roof = Rgb{0.5, 0.42, 0.4}; s.crown = parapet(0.8, PINK); mass(out, body, H, s); }
  diamonds(out, body, 0.4, H - 0.5, 3.4, 2.9, PALE);
  const double gx = -46.2, gz = 20.8;
  const TowerFace glass = F(FaceKind::curtain, "metal", {0.62, 0.68, 0.66}, Rgb{0.62, 0.72, 0.72}, 3.4, NAN, 4.6);
  const P2 corner[3] = {f.at(gx, gz - cut), f.at(gx, gz), f.at(gx + cut, gz)};
  faceBand(out, Ring{corner[0], corner[1]}, 0, H - 1.5, glass);
  faceBand(out, Ring{corner[1], corner[2]}, 0, H - 1.5, glass);
  const P2 cc = f.at(gx + 8.5, gz - 8.5);
  for (int k = 0; k < 4; k++) {
    prism(out, cc.x, cc.z, 1 + k * 6, 5.4 + k * 6, 7.4, 14, {0.86, 0.8, 0.66}, surfaceTag("stucco"), 7.4, false);
    prism(out, cc.x, cc.z, 5.4 + k * 6, 6.2 + k * 6, 7.6, 14, {0.9, 0.72, 0.3}, 0.5, 7.6, false);
  }
  capPolygon(out, Ring{f.at(gx, gz - cut), f.at(gx, gz), f.at(gx + cut, gz)}, H - 1.5, {0.5, 0.42, 0.4}, 0);
  gbox(out, f, gx, gx + cut + 1, gz - 1, gz + 0.6, H - 1.5, H + 0.3, PINK, surfaceTag("granite"));
  gbox(out, f, gx - 1, gx + 0.6, gz - cut - 1, gz + 0.6, H - 1.5, H + 0.3, PINK, surfaceTag("granite"));
  wallText(out, f, "NEIMAN MARCUS", gx + cut + 13, gz + 0.3, 0, 1, H - 5.5, 1.7, {0.96, 0.96, 0.95}, 0.15);
}

// ---- :974 hallidieBuilding
inline void hallidieBuilding(MeshBuilder& out, const Fit& fit) {
  static const std::vector<double> REF = {-15.4, -23.1, 16.6, -23.0, 16.3, 3.2, 16.2, 11.3, 16.2, 14.9, 16.2, 22.5, 13.7, 22.5, 9.1, 22.5, 0.3, 22.4, -4.2, 22.4, -9.2, 22.4, -18.2, 22.2, -18.1, 12.1, -18.0, 8.5, -15.6, 8.5, -15.6, -3.8};
  const Frame f = gridFrame(fit, REF, 1, 0);
  const double H = fit.height > 20 && fit.height < 45 ? fit.height : 30;
  const Rgb IRON{0.1, 0.12, 0.16}, GOLD{0.72, 0.58, 0.22};
  { TowerSpec s; s.height = H; s.tiers = {T(1, F(FaceKind::punched, "stucco", {0.72, 0.7, 0.66}, Rgb{0.2, 0.21, 0.23}, 4, 0.8, 3.9))}; s.roof = Rgb{0.5, 0.49, 0.47}; mass(out, f.ring, H, s); }
  const P2 a = f.at(16.2, 22.6), b = f.at(-18.2, 22.5);
  const Ring front = {a, b};
  faceBand(out, front, 0, 4.6, F(FaceKind::curtain, "metal", {0.12, 0.12, 0.13}, Rgb{0.17, 0.18, 0.2}, 3.4, NAN, 4.6));
  faceBand(out, front, 4.6, H - 2.4, F(FaceKind::curtain, "metal", {0.16, 0.17, 0.2}, Rgb{0.62, 0.72, 0.74}, 1.55, NAN, 3.55));
  for (double y : {11.5, 22.2}) {
    gbox(out, f, -18.4, 16.4, 22.4, 23.4, y, y + 0.9, GOLD, surfaceTag("metal"));
    gbox(out, f, -18.4, 16.4, 22.4, 23.6, y + 0.9, y + 1.3, IRON, surfaceTag("metal"));
  }
  gbox(out, f, -18.6, 16.6, 22.4, 24.1, H - 2.4, H - 0.4, IRON, surfaceTag("metal"));
  gbox(out, f, -18.6, 16.6, 22.4, 24.1, H - 1.4, H - 0.9, GOLD, surfaceTag("metal"));
  for (double x = -18; x < 16.5; x += 1.7) gbox(out, f, x, x + 0.5, 23.4, 23.9, H - 0.4, H + 0.9, IRON, surfaceTag("metal"));
  for (double x : {-12.5, 10.5}) {
    for (double y = 5.2; y < H - 3; y += 3.55) {
      gbox(out, f, x - 1.5, x + 1.5, 23.3, 24.6, y, y + 0.2, IRON, surfaceTag("metal"));
      gbox(out, f, x - 1.5, x + 1.5, 24.5, 24.7, y, y + 1, IRON, surfaceTag("metal"));
      gbox(out, f, x - 0.15, x + 0.15, 23.6, 23.9, y, y + 3.55, IRON, surfaceTag("metal"));
    }
  }
}

// ---- :1017 gumps
inline void gumps(MeshBuilder& out, const Fit& fit) {
  static const std::vector<double> REF = {13.6, 18.8, -12.4, 18.9, -12.3, 3.2, -14.3, 3.2, -14.4, -18.2, 13.5, -18.2};
  const Frame f = gridFrame(fit, REF, 0, -1);
  const double H = fit.height > 8 && fit.height < 25 ? fit.height : 13;
  const Rgb CREAM{0.84, 0.81, 0.73};
  TowerSpec sp; sp.height = H;
  BaseSpec b; b.height = 5; b.face = F(FaceKind::curtain, "metal", {0.09, 0.09, 0.1}, Rgb{0.15, 0.16, 0.17}, 3.4, NAN, 5); b.canopy = BaseSpec::Canopy{0.8, Rgb{0.09, 0.09, 0.1}}; sp.base = b;
  TowerFace t0 = F(FaceKind::punched, "ashlar", CREAM, Rgb{0.2, 0.21, 0.23}, 3.6, 0.42, 4.2); t0.arched = true;
  sp.tiers = {T(H - 1.4, t0), Tc(H, F(FaceKind::blank, "ashlar", CREAM), 0.7, 0.7, CREAM)};
  sp.roof = Rgb{0.5, 0.49, 0.47};
  mass(out, f.ring, H, sp);
  wallText(out, f, "GUMP'S", 0, -18.3, 0, -1, 5.4, 1.1, GOLD_LEAF, 0.1);
}

// ---- :1049 hotelUnionSquare
inline void hotelUnionSquare(MeshBuilder& out, const Fit& fit) {
  static const std::vector<double> REF = {-12.9, -24.5, 5.0, -24.6, 5.1, -11.7, 5.1, 4.7, 7.7, 4.7, 7.7, 8.0, 5.0, 8.0, 5.0, 10.7, 17.8, 10.6, 17.8, 9.3, 24.1, 9.2, 24.1, 10.5, 27.6, 10.4, 27.7, 17.8, -12.7, 18.0};
  const Frame f = gridFrame(fit, REF, -1, 0);
  const double H = fit.height > 15 && fit.height < 35 ? fit.height : 25;
  TowerSpec sp; sp.height = H;
  BaseSpec b; b.height = 4.6; b.face = F(FaceKind::curtain, "metal", {0.1, 0.1, 0.11}, Rgb{0.16, 0.17, 0.18}, 3, NAN, 4.6); b.canopy = BaseSpec::Canopy{1, Rgb{0.1, 0.1, 0.11}}; sp.base = b;
  sp.tiers = {Tc(1, F(FaceKind::punched, "brick", {0.48, 0.28, 0.24}, Rgb{0.85, 0.85, 0.83}, 2.4, 0.45, 3.4), 0.5, 0.6, Rgb{0.86, 0.84, 0.8})};
  sp.roof = Rgb{0.45, 0.42, 0.4};
  mass(out, f.ring, H, sp);
  wallText(out, f, "HOTEL UNION SQUARE", -13.4, -3, -1, 0, 5, 0.9, GOLD_LEAF, 0.08);
}

// ---- :1062 macysMens
inline void macysMens(MeshBuilder& out, const Fit& fit) {
  static const std::vector<double> REF = {-35.5, 19.5, -34.8, -20.7, 32.6, -21.0, 32.7, 1.7, 25.7, 1.7, 25.7, 8.3, 42.4, 8.2, 42.5, 20.3, -3.3, 19.6};
  const Frame f = gridFrame(fit, REF, 0, -1);
  const double H = fit.height > 20 && fit.height < 45 ? fit.height : 33;
  const Rgb TRAV{0.82, 0.79, 0.73};
  TowerSpec sp; sp.height = H;
  BaseSpec b; b.height = 6; b.face = F(FaceKind::curtain, "metal", {0.25, 0.25, 0.26}, Rgb{0.17, 0.18, 0.19}, 4, NAN, 6); b.canopy = BaseSpec::Canopy{1.6, TRAV}; sp.base = b;
  TowerFace t1 = F(FaceKind::fins, "ashlar", TRAV, Rgb{0.18, 0.19, 0.2}, 7, 0.22, 3.4); t1.depth = 1.4;
  sp.tiers = {T(H * 0.55, F(FaceKind::blank, "ashlar", TRAV)), T(H - 3.5, t1), T(H, F(FaceKind::blank, "ashlar", TRAV))};
  sp.roof = Rgb{0.55, 0.53, 0.5};
  mass(out, f.ring, H, sp);
  wallText(out, f, "MACY'S", 20, -21.1, 0, -1, H - 2.4, 1.2, {0.2, 0.2, 0.21}, 0.1);
}

// ---- :1088 vcMorris
inline void vcMorris(MeshBuilder& out, const Fit& fit) {
  static const std::vector<double> REF = {-7.2, -9.3, 7.2, -9.3, 7.2, 9.3, -0.3, 9.3, -7.2, 9.3};
  const Frame f = gridFrame(fit, REF, 0, -1);
  const double H = fit.height > 6 && fit.height < 20 ? fit.height : 11;
  const Rgb BRICK{0.74, 0.62, 0.44};
  { TowerSpec s; s.height = H; s.tiers = {T(1, F(FaceKind::blank, "brick", BRICK))}; s.roof = Rgb{0.5, 0.46, 0.42}; s.crown = parapet(0.5, Rgb{0.86, 0.84, 0.8}); mass(out, f.ring, H, s); }
  const double cx = -1.5, cz = -9.4;
  const int seg = 12;
  auto arcOf = [&](double r0, double r1, const Rgb& c, double o, double tag) {
    for (int k = 0; k < seg; k++) {
      const double a0 = ((double)k / seg) * M_PI, a1 = ((double)(k + 1) / seg) * M_PI;
      auto P = [&](double a, double r) -> V3 { const P2 p = f.at(cx - jsCos(a) * r, cz - o); return {p.x, 1.2 + jsSin(a) * r, p.z}; };
      const P2 n = f.dir(0, -1);
      out.quad({P(a0, r0), P(a1, r0), P(a1, r1), P(a0, r1)}, {n.x, 0, n.z}, UVQ, c, tag);
    }
  };
  auto arc = [&](double r0, double r1, const Rgb& c, double o) { arcOf(r0, r1, c, o, surfaceTag("brick")); };
  auto arcDark = [&](double r0, double r1) { arcOf(r0, r1, {0.08, 0.08, 0.09}, 0.16, surfaceTag("metal")); };
  arcDark(0, 3.1);
  arc(3.1, 3.9, {0.78, 0.66, 0.48}, 0.3);
  arc(3.9, 4.6, {0.7, 0.58, 0.4}, 0.2);
  arc(4.6, 5.2, {0.78, 0.66, 0.48}, 0.1);
  gbox(out, f, cx - 3.1, cx + 3.1, cz - 0.2, cz + 0.1, 0, 1.4, {0.08, 0.08, 0.09}, surfaceTag("metal"));
  for (double y = 2; y < H - 1; y += 0.9) gbox(out, f, -6.9, -6.1, cz - 0.12, cz, y, y + 0.45, {0.3, 0.26, 0.2}, surfaceTag("brick"));
}

// ---- :1137 gearyTheater (body is a tower-grammar spec; banners' sign() letters are no-ops)
inline void gearyTheater(MeshBuilder& out, const Fit& fit) {
  {
    TowerSpec sp; sp.height = 23;
    BaseSpec b; b.height = 6.5; b.face = F(FaceKind::curtain, "metal", {0.35, 0.3, 0.22}, Rgb{0.5, 0.42, 0.24}, 3.5, NAN, 6.5); b.canopy = BaseSpec::Canopy{2.2, Rgb{0.72, 0.66, 0.52}}; sp.base = b;
    TowerFace t0 = F(FaceKind::punched, "terracotta", {0.8, 0.76, 0.66}, Rgb{0.22, 0.24, 0.26}, 5.2, 0.42, 11); t0.arched = true;
    sp.tiers = {Tc(17.5, t0, 0.5, 0.5), Tc(23, F(FaceKind::punched, "terracotta", {0.8, 0.76, 0.66}, Rgb{0.4, 0.44, 0.4}, 5.2, 0.75, 5.5), 1.3, 1.2)};
    sp.roof = Rgb{0.5, 0.48, 0.44};
    tower(out, fit, sp);
  }
  const Ring r = towerRing(fit);
  int fi = 0; double lowest = INFINITY;
  for (size_t i = 0; i < r.size(); i++) {
    const P2 a = r[i], b = r[(i + 1) % r.size()];
    if (hyp(b.x - a.x, b.z - a.z) > 4 && (a.z + b.z) / 2 < lowest) { lowest = (a.z + b.z) / 2; fi = (int)i; }
  }
  const P2 a = r[fi], b = r[(fi + 1) % r.size()];
  const double L = hyp(b.x - a.x, b.z - a.z);
  const double tz = (b.z - a.z) / L, tx = (b.x - a.x) / L;
  const double mx = (a.x + b.x) / 2, mz = (a.z + b.z) / 2;
  double nx = tz, nz = -tx;
  if (nx * mx + nz * mz < 0) { nx = -nx; nz = -nz; }
  const double h = jsAtan2(nx, nz);
  const double rx = -nz, rz = nx;
  struct Ban { double f; Rgb col; };
  const Ban banners[3] = {{-0.2, {0.1, 0.17, 0.45}}, {-0.05, {0.36, 0.58, 0.82}}, {0.13, {0.45, 0.6, 0.22}}};
  for (const Ban& bn : banners) {
    const double x = mx + rx * bn.f * L + nx * 0.5, z = mz + rz * bn.f * L + nz * 0.5;
    boxAlong(out, x, 11.8, z, 0.6, 3.3, 0.02, h, bn.col, 0);
    SignSpec ss; ss.type = "flat"; ss.text = std::string(1, "ACT"[&bn - banners]); ss.h = 0.9; ss.face = "grotesque"; ss.weight = "bold"; ss.colour = Rgb{0.97, 0.97, 0.95}; ss.lit = "none";  // :1169
    sign(out, ss, signPoint(x + nx * 0.04, 9.4, z + nz * 0.04, h));
  }
}

// parts.ts:580 edgeFacing (bearing 180), as in sf_mission_bay_a.hpp
inline int edgeFacing(const Ring& ring, double bearing = 180) {
  const double bx = jsSin((bearing * M_PI) / 180), bz = jsCos((bearing * M_PI) / 180);
  int best = 0;
  double score = -INFINITY;
  for (size_t i = 0; i < ring.size(); i++) {
    const P2 a = ring[i], b = ring[(i + 1) % ring.size()];
    const double L = jsOr1(hyp(b.x - a.x, b.z - a.z));
    const double s = ((b.z - a.z) / L) * bx + (-(b.x - a.x) / L) * bz + L * 0.02;
    if (s > score) { score = s; best = (int)i; }
  }
  return best;
}

// ---- :1317 gearyBillboardBlock
inline void gearyBillboardBlock(MeshBuilder& out, const Fit& fit) {
  const double H = fit.height > 18 && fit.height < 40 ? fit.height : 27;
  const Rgb BEIGE{0.8, 0.72, 0.6};
  {
    TowerSpec sp; sp.height = H;
    BaseSpec b; b.height = 5; b.face = F(FaceKind::curtain, "metal", {0.24, 0.23, 0.22}, Rgb{0.18, 0.2, 0.22}, 3.4, NAN, 5); b.canopy = BaseSpec::Canopy{1, Rgb{0.25, 0.24, 0.23}}; sp.base = b;
    sp.tiers = {T(0.9, F(FaceKind::punched, "terracotta", BEIGE, Rgb{0.2, 0.21, 0.23}, 3, 0.5, 3.2)), Tc(1, F(FaceKind::punched, "terracotta", BEIGE, Rgb{0.2, 0.21, 0.23}, 3, 0.55, 3), 1.1, 0.9)};
    sp.roof = Rgb{0.5, 0.48, 0.45};
    tower(out, fit, sp);
  }
  const Ring ring = towerRing(fit);
  const EdgeAt e = edgeAt(ring, edgeFacing(ring, 180));
  const double sgn = e.nz <= 0 ? 1 : -1;
  const double nx = e.nx * sgn, nz = e.nz * sgn;
  const double w = jsMin(16, e.L * 0.85);
  auto P = [&](double u, double v, double y) -> V3 { return {e.mid.x + e.tx * u + nx * v, y, e.mid.z + e.tz * u + nz * v}; };
  const double back = -2.5, y0 = H + 1.5, y1 = y0 + 5.5;
  const Rgb STEELG{0.3, 0.3, 0.31};
  for (double u : {-w / 2 + 1, 0.0, w / 2 - 1}) {
    const V3 a = P(u, back - 0.4, 0), b = P(u, back - 2.2, 0);
    prism(out, a[0], a[2], H, y0 + 0.2, 0.12, 4, STEELG, surfaceTag("metal"));
    prism(out, b[0], b[2], H, y0 - 1, 0.1, 4, STEELG, surfaceTag("metal"));
  }
  auto panel = [&](double ua, double ub, double ya, double yb, double d, const Rgb& c, double tag = 0) {
    out.quad({P(ua, back + d, ya), P(ub, back + d, ya), P(ub, back + d, yb), P(ua, back + d, yb)}, {nx, 0, nz}, UVQ, c, tag);
  };
  const V3 m = P(0, back - 0.15, (y0 + y1) / 2);
  boxAlong(out, m[0], m[1], m[2], w / 2 + 0.2, (y1 - y0) / 2 + 0.2, 0.15, jsAtan2(nx, nz), {0.2, 0.2, 0.21}, surfaceTag("metal"));
  panel(-w / 2, w / 2, y0, y1, 0.02, {0.86, 0.8, 0.74});
  const Rgb figures[5] = {{0.62, 0.18, 0.2}, {0.2, 0.24, 0.4}, {0.78, 0.62, 0.5}, {0.15, 0.15, 0.17}, {0.7, 0.35, 0.22}};
  for (int i = 0; i < 5; i++) {
    const double fu = -w / 2 + w * 0.12 + (i * (w * 0.62)) / (5 - 1);
    panel(fu - 0.55, fu + 0.55, y0 + 0.3, y1 - 1.2, 0.04, figures[i]);
    panel(fu - 0.3, fu + 0.3, y1 - 1.2, y1 - 0.4, 0.04, {0.78, 0.6, 0.5});
  }
  panel(w / 2 - 3.4, w / 2 - 1, y0 + 1.6, y0 + 4, 0.04, {0.62, 0.52, 0.46});
}

// :1365
inline void gslab(MeshBuilder& out, const Frame& f, double x0, double x1, double z0, double z1, double y, const Rgb& c, double tag = 0) {
  auto P = [&](double x, double z) -> V3 { const P2 p = f.at(x, z); return {p.x, y, p.z}; };
  out.quad({P(x0, z0), P(x1, z0), P(x1, z1), P(x0, z1)}, {0, 1, 0}, UVQ, c, tag);
}

// ---- :1399 unionSquarePlaza
inline void unionSquarePlaza(MeshBuilder& out, const Fit& fit) {
  const double hx = jsMin(72, jsMax(42, fit.hx == 0 ? 60 : fit.hx));
  const double hz = jsMin(50, jsMax(28, fit.hz == 0 ? 39 : fit.hz));
  const Frame f = ownFrame(Ring{{-hx, -hz}, {hx, -hz}, {hx, hz}, {-hx, hz}});
  const double GRAN = surfaceTag("granite"), MET = surfaceTag("metal"), GLS = surfaceTag("glass");
  const Rgb DARK{0.36, 0.36, 0.35}, MID{0.48, 0.47, 0.45}, PALE{0.6, 0.58, 0.55}, CREAM{0.62, 0.56, 0.49}, LAWN{0.23, 0.33, 0.17}, HEDGE{0.19, 0.31, 0.15};
  const Rgb MAROON{0.33, 0.16, 0.14}, STEEL{0.86, 0.87, 0.89}, STONE{0.88, 0.86, 0.82}, GLOBE{1, 0.95, 0.82}, UMBRELLA{0.12, 0.34, 0.2};
  auto gAt = [&](double x, double z) -> double { return fit.groundAt ? fit.groundAt(x, z) : 0; };
  auto sample = [&](double x0, double x1, double z0, double z1, bool hi) -> double {  // :1422
    const double nx = jsMax(1, std::ceil((x1 - x0) / 2)), nz = jsMax(1, std::ceil((z1 - z0) / 2));
    double v = hi ? -INFINITY : INFINITY;
    for (int i = 0; i <= nx; i++) for (int j = 0; j <= nz; j++) {
      const double g = gAt(x0 + ((x1 - x0) * i) / nx, z0 + ((z1 - z0) * j) / nz);
      v = hi ? jsMax(v, g) : jsMin(v, g);
    }
    return v;
  };
  auto hiG = [&](double x0, double x1, double z0, double z1) { return sample(x0, x1, z0, z1, true); };
  auto loG = [&](double x0, double x1, double z0, double z1) { return sample(x0, x1, z0, z1, false); };
  const double deck = gAt(0, 0) + 1.5;
  auto block = [&](double x0, double x1, double z0, double z1, double y, const Rgb& side, const std::optional<Rgb>& top, double topTag_ = NAN, double sideTag_ = NAN) {
    const double topTag = std::isnan(topTag_) ? GRAN : topTag_, sideTag = std::isnan(sideTag_) ? GRAN : sideTag_;  // :1441
    if (x1 - x0 < 0.05 || z1 - z0 < 0.05) return;
    const double y0 = jsMin(loG(x0, x1, z0, z1), y) - 0.4;
    out.quad({V3{x0, y0, z0}, V3{x1, y0, z0}, V3{x1, y, z0}, V3{x0, y, z0}}, {0, 0, -1}, UVQ, side, sideTag);
    out.quad({V3{x1, y0, z1}, V3{x0, y0, z1}, V3{x0, y, z1}, V3{x1, y, z1}}, {0, 0, 1}, UVQ, side, sideTag);
    out.quad({V3{x0, y0, z1}, V3{x0, y0, z0}, V3{x0, y, z0}, V3{x0, y, z1}}, {-1, 0, 0}, UVQ, side, sideTag);
    out.quad({V3{x1, y0, z0}, V3{x1, y0, z1}, V3{x1, y, z1}, V3{x1, y, z0}}, {1, 0, 0}, UVQ, side, sideTag);
    if (top) gslab(out, f, x0, x1, z0, z1, y, *top, topTag);
  };
  auto cuts = [&](double a, double b, double c) {  // :1452
    std::vector<double> r = {a};
    for (double v = std::floor(a / c) * c + c; v < b - 0.01; v += c) if (v > a + 0.01) r.push_back(v);
    r.push_back(b);
    return r;
  };
  auto pave = [&](double x0, double x1, double z0, double z1, double y, const std::function<Rgb(double, double)>& colour, double cell = 4) {  // :1458
    const auto xs = cuts(x0, x1, cell), zs = cuts(z0, z1, cell);
    for (size_t i = 0; i + 1 < xs.size(); i++) for (size_t j = 0; j + 1 < zs.size(); j++) {
      const double ix = std::floor((xs[i] + xs[i + 1]) / 2 / cell), iz = std::floor((zs[j] + zs[j + 1]) / 2 / cell);
      gslab(out, f, xs[i], xs[i + 1], zs[j], zs[j + 1], y, colour(ix, iz), GRAN);
    }
  };
  auto mod = [](double a, double n) { return std::fmod(std::fmod(a, n) + n, n); };
  auto checker = [&](double ix, double iz) -> Rgb { const bool a = mod(ix, 3) == 0, b = mod(iz, 3) == 0; return a && b ? MID : a || b ? DARK : CREAM; };
  auto terracePaving = [&](double ix, double iz) -> Rgb { return mod(ix + iz, 2) != 0 ? PALE : CREAM; };
  auto flight = [&](double x0, double x1, double z0, double z1, char foot, double yFoot, double yHead, double riser = 0.16, const Rgb* top_ = nullptr, const Rgb* side_ = nullptr) {
    const Rgb top = top_ ? *top_ : PALE, side = side_ ? *side_ : MID;  // :1482
    const double rise = yHead - yFoot;
    const double n = jsMax(1, jsRound(std::fabs(rise) / riser));
    const double len = foot == 'w' || foot == 'e' ? x1 - x0 : z1 - z0;
    for (int i = 0; i < n; i++) {
      const double a = (i / n) * len, b = ((i + 1) / n) * len;
      const double y = rise >= 0 ? yFoot + ((i + 1) / n) * rise : yFoot + (i / n) * rise;
      double r[4];
      if (foot == 's') { r[0] = x0; r[1] = x1; r[2] = z0 + a; r[3] = z0 + b; }
      else if (foot == 'n') { r[0] = x0; r[1] = x1; r[2] = z1 - b; r[3] = z1 - a; }
      else if (foot == 'w') { r[0] = x0 + a; r[1] = x0 + b; r[2] = z0; r[3] = z1; }
      else { r[0] = x1 - b; r[1] = x1 - a; r[2] = z0; r[3] = z1; }
      block(r[0], r[1], r[2], r[3], jsMax(y, hiG(r[0], r[1], r[2], r[3]) + 0.05), side, top);
    }
  };
  auto handrail = [&](double x, double z, double y0, double x2, double z2, double y1) {  // :1498
    gstrut(out, f, {x, y0 + 0.95, z}, {x2, y1 + 0.95, z2}, 0.05, 0.05, STEEL);
    for (double t : {0.0, 0.5, 1.0}) {
      const double px = x + (x2 - x) * t, pz = z + (z2 - z) * t, py = y0 + (y1 - y0) * t;
      gcol(out, f, px, pz, py - 0.1, py + 0.95, 0.03, STEEL, 4);
    }
  };
  auto lawnTier = [&](double x0, double x1, double z0, double z1, double y) { block(x0, x1, z0, z1, y, PALE, LAWN, 0); };  // :1508
  typedef std::pair<double, double> Pr;
  auto between = [&](double a, double b, std::vector<Pr> holes) {  // :1512
    std::vector<Pr> r;
    double at = a;
    std::stable_sort(holes.begin(), holes.end(), [](const Pr& p, const Pr& q) { return p.first < q.first; });
    for (const Pr& h : holes) {
      if (h.first > at + 0.05) r.push_back({at, jsMin(h.first, b)});
      at = jsMax(at, h.second);
    }
    if (b > at + 0.05) r.push_back({at, b});
    return r;
  };
  const double zP = -hz + 13, zH = zP - 2.5, xPW = -hx + 12, xPE = hx - 10, xSplit = -14, zNW = 4, zNE = 14, STEPS = 8;  // :1524
  block(xSplit, xPE, zP, zNE, deck, MID, std::nullopt);
  block(xPW, xSplit, zP, zNW, deck, MID, std::nullopt);
  pave(xSplit, xPE, zP, zNE, deck, checker);
  pave(xPW, xSplit, zP, zNW, deck, checker);
  const std::vector<Pr> gearyFlights = {{-38, -28}, {-6, 6}, {24, 34}};  // :1540
  for (const Pr& ab : gearyFlights) {
    const double a = ab.first, b = ab.second;
    const double yF = hiG(a, b, -hz - 2.5, -hz - 1.5);
    flight(a, b, -hz, zP, 's', yF, deck);
    const std::vector<double> xs3 = b - a > 10 ? std::vector<double>{a + 0.6, (a + b) / 2, b - 0.6} : std::vector<double>{a + 0.6, b - 0.6};
    for (double x : xs3) handrail(x, -hz + 0.4, yF, x, zP - 0.3, deck);
  }
  for (const Pr& ab : between(-hx, hx, gearyFlights)) {  // :1546
    const double a = ab.first, b = ab.second;
    const double gS = loG(a, b, -hz - 2.5, -hz - 1.5);
    const double d = jsMax(0, deck - gS);
    block(a, b, zH, zP, deck, MID, std::nullopt);
    pave(a, b, zH, zP, deck, [&](double, double) { return PALE; }, 4);
    block(a + 0.4, b - 0.4, zH + 0.3, zP - 0.9, deck + 0.4, PALE, PALE);
    block(a + 0.6, b - 0.6, zH + 0.5, zP - 1.1, deck + 1.05, HEDGE, HEDGE, 0, 0);
    const double L1 = jsMax(deck - d * 0.38, hiG(a, b, zH - 4, zH) + 0.12);
    const double L2 = jsMax(jsMin(deck - d * 0.72, L1), hiG(a, b, zH - 8, zH - 4) + 0.12);
    const double L3 = jsMax(jsMin(gS + 0.45, L2), hiG(a, b, -hz, zH - 8) + 0.12);
    lawnTier(a, b, zH - 4, zH, L1);
    lawnTier(a, b, zH - 8, zH - 4, L2);
    lawnTier(a, b, -hz, zH - 8, L3);
  }
  for (const Pr& zz : std::vector<Pr>{{zP, zP + 10}, {zP + 10, zP + 20}, {zP + 20, zNW}}) {  // :1563
    const double z0 = zz.first, z1 = zz.second;
    if (z1 - z0 < 0.5) continue;
    const double yF = hiG(-hx - 2.5, -hx - 1.5, z0, z1);
    flight(-hx, xPW, z0, z1, 'w', yF, deck);
    handrail(-hx + 0.4, (z0 + z1) / 2, yF, xPW - 0.3, (z0 + z1) / 2, deck);
  }
  const Pr stocktonFlight{-7, 7};  // :1571
  {
    const double yF = hiG(hx + 1.5, hx + 2.5, stocktonFlight.first, stocktonFlight.second);
    flight(xPE, hx, stocktonFlight.first, stocktonFlight.second, 'e', yF, deck);
    for (double z : {stocktonFlight.first + 0.6, 0.0, stocktonFlight.second - 0.6}) handrail(hx - 0.4, z, yF, xPE + 0.3, z, deck);
  }
  for (const Pr& ab : between(zP, zNE, {stocktonFlight})) {  // :1577
    const double a = ab.first, b = ab.second;
    const double gE = loG(hx + 1.5, hx + 2.5, a, b);
    const double d = jsMax(0, deck - gE);
    const double L1 = jsMax(deck - d * 0.38, hiG(xPE, xPE + 3.5, a, b) + 0.12);
    const double L2 = jsMax(jsMin(deck - d * 0.72, L1), hiG(xPE + 3.5, xPE + 7, a, b) + 0.12);
    const double L3 = jsMax(jsMin(gE + 0.45, L2), hiG(xPE + 7, hx, a, b) + 0.12);
    lawnTier(xPE, xPE + 3.5, a, b, L1);
    lawnTier(xPE + 3.5, xPE + 7, a, b, L2);
    lawnTier(xPE + 7, hx, a, b, L3);
  }
  const double TW = jsMax(deck + 1.0, hiG(-hx, xSplit, zNW + STEPS, hz) + 0.15);  // :1589
  const double TE = jsMax(jsMax(deck + 1.0, hiG(xSplit, hx, zNE + STEPS, hz) + 0.15), hiG(xPE, hx, zNE, zNE + STEPS) + 0.15);
  const std::vector<Pr> westCuts = {{-42, -38}, {-26, -22}}, eastCuts = {{-2.5, 2.5}, {20, 24}, {38, 42}};
  for (const Pr& ab : between(-hx, xSplit, westCuts)) flight(ab.first, ab.second, zNW, zNW + STEPS, 's', deck, TW, 0.42, &MID, &DARK);
  for (const Pr& ab : westCuts) {
    flight(ab.first, ab.second, zNW, zNW + STEPS, 's', deck, TW, 0.16);
    handrail((ab.first + ab.second) / 2, zNW + 0.3, deck, (ab.first + ab.second) / 2, zNW + STEPS - 0.3, TW);
  }
  for (const Pr& ab : between(xSplit, xPE, eastCuts)) flight(ab.first, ab.second, zNE, zNE + STEPS, 's', deck, TE, 0.34, &MID, &DARK);
  for (const Pr& ab : eastCuts) {
    flight(ab.first, ab.second, zNE, zNE + STEPS, 's', deck, TE, 0.16);
    handrail((ab.first + ab.second) / 2, zNE + 0.3, deck, (ab.first + ab.second) / 2, zNE + STEPS - 0.3, TE);
  }
  block(xPE, hx, zNE, zNE + STEPS, TE, MID, std::nullopt);
  pave(xPE, hx, zNE, zNE + STEPS, TE, terracePaving);
  const std::vector<Pr> postFlights = {{-40, -34}, {2, 8}, {26, 31}};  // :1609
  std::map<double, double> runOf;
  for (const Pr& ab : postFlights) {
    const double a = ab.first, b = ab.second;
    const double T = (a + b) / 2 < xSplit ? TW : TE;
    const double yF = hiG(a, b, hz + 1.5, hz + 2.5);
    if (T - yF < 0.3) continue;
    const double n = jsRound((T - yF) / 0.16);
    const double run = n * 0.32;
    runOf[a] = run;
    flight(a, b, hz - run, hz, 'n', yF, T);
    handrail(a + 0.4, hz - 0.3, yF, a + 0.4, hz - run + 0.3, T);
    handrail(b - 0.4, hz - 0.3, yF, b - 0.4, hz - run + 0.3, T);
  }
  auto terrace = [&](double x0, double x1, double z0, double T) {  // :1623
    std::vector<Pr> holes;
    for (const Pr& p : postFlights) if (runOf.count(p.first)) holes.push_back(p);
    std::set<double> xset = {x0, x1};
    for (const Pr& h : holes) { if (h.first > x0 && h.first < x1) xset.insert(h.first); if (h.second > x0 && h.second < x1) xset.insert(h.second); }
    const std::vector<double> xs(xset.begin(), xset.end());
    for (size_t i = 0; i + 1 < xs.size(); i++) {
      const double a = xs[i], b = xs[i + 1];
      const Pr* fl = nullptr;
      for (const Pr& h : holes) if (h.first <= a + 0.01 && h.second >= b - 0.01) { fl = &h; break; }
      const double z1 = fl ? hz - runOf[fl->first] : hz;
      block(a, b, z0, z1, T, MID, std::nullopt);
      pave(a, b, z0, z1, T, terracePaving);
      if (fl) continue;
      block(a + 0.3, b - 0.3, hz - 2.4, hz - 0.9, T + 0.85, HEDGE, HEDGE, 0, 0);
      if (T - loG(a, b, hz + 1.5, hz + 2.5) > 0.5) {
        gstrut(out, f, {a + 0.1, T + 1.0, hz - 0.2}, {b - 0.1, T + 1.0, hz - 0.2}, 0.05, 0.05, STEEL);
        for (double x : cuts(a + 0.1, b - 0.1, 2)) gcol(out, f, x, hz - 0.2, T, T + 1.0, 0.03, STEEL, 4);
      }
    }
  };
  terrace(-hx, xSplit, zNW + STEPS, TW);
  terrace(xSplit, hx, zNE + STEPS, TE);
  if (TW - TE > 0.3) {
    gstrut(out, f, {xSplit - 0.2, TW + 1.0, zNW + STEPS}, {xSplit - 0.2, TW + 1.0, hz - 0.3}, 0.05, 0.05, STEEL);
    for (double z : cuts(zNW + STEPS, hz - 0.3, 2)) gcol(out, f, xSplit - 0.2, z, TW, TW + 1.0, 0.03, STEEL, 4);
  }
  block(-hx + 6, -20, zNW + STEPS + 3, hz - 5, TW + 0.4, PALE, LAWN, 0);
  block(-10, 22, zNE + STEPS + 3, hz - 5, TE + 0.4, PALE, LAWN, 0);
  for (int i = 0; i < 3; i++) {  // :1655 the Dewey Monument
    const double w = 6.6 - i * 0.95;
    gbox(out, f, -w, w, -w, w, deck + i * 0.4, deck + (i + 1) * 0.4, STONE, GRAN);
  }
  gbox(out, f, -3.2, 3.2, -3.2, 3.2, deck + 1.2, deck + 4.6, STONE, GRAN);
  gbox(out, f, -3.7, 3.7, -3.7, 3.7, deck + 4.6, deck + 5.2, STONE, GRAN);
  gcol(out, f, 0, 0, deck + 5.2, deck + 22.3, 0.93, STONE, 24, 0.75, GRAN);
  auto table = [&](double x, double z, double y, bool umbrella) {  // :1687
    { const P2 p = f.at(x, z), q = f.at(x + 1, z); const Rgb cloth = UMBRELLA; if (fine::cafe(out, p.x, y, p.z, std::atan2(-(q.z - p.z), q.x - p.x), 0.62, {0.24, 0.3, 0.24}, {0.24, 0.3, 0.24}, umbrella ? &cloth : nullptr)) return; }   // (port) furniture_marks.hpp
    gcol(out, f, x, z, y, y + 0.72, 0.05, {0.2, 0.22, 0.2}, 6, 0.05, MET);
    gcol(out, f, x, z, y + 0.72, y + 0.76, 0.42, {0.24, 0.3, 0.24}, 10, 0.42, MET);
    if (!umbrella) return;
    gcol(out, f, x, z, y + 0.76, y + 2.2, 0.03, {0.85, 0.85, 0.83}, 4);
    gcol(out, f, x, z, y + 1.85, y + 2.35, 1.3, UMBRELLA, 8, 0.06, 0);
  };
  {  // :1670 the café pavilion
    const double cx = hx - 18, cz = zNE + STEPS + 7, y = TE;
    gbox(out, f, cx - 6.5, cx + 6.5, cz - 4.5, cz + 4.5, y, y + 3.6, {0.42, 0.52, 0.56}, GLS);
    gbox(out, f, cx - 6.9, cx + 6.9, cz - 4.9, cz + 4.9, y + 3.6, y + 4.1, {0.22, 0.22, 0.23}, MET);
    for (double dx : {-6.9, 6.9}) for (double dz : {-4.9, 4.9}) gcol(out, f, cx + dx, cz + dz, y, y + 4.1, 0.16, {0.22, 0.22, 0.23}, 6, 0.16, MET);
    const double tx = cx - 6.9 - 7.5;
    gbox(out, f, tx - 0.2, cx - 6.9, cz - 4.9, cz + 4.9, y + 4.0, y + 4.16, {0.26, 0.26, 0.27}, MET);
    for (double dz : {-4.4, 0.0, 4.4}) gcol(out, f, tx, cz + dz, y, y + 4.0, 0.14, {0.22, 0.22, 0.23}, 6, 0.14, MET);
    const double TT[4][2] = {{tx + 2, cz - 2.5}, {tx + 5, cz - 2.5}, {tx + 2, cz + 2.5}, {tx + 5, cz + 2.5}};
    for (const auto& p : TT) table(p[0], p[1], y, false);
  }
  gbox(out, f, xPW + 4, xPW + 11, zP + 6, zP + 11, deck, deck + 3.2, {0.42, 0.52, 0.56}, GLS);  // :1683
  gbox(out, f, xPW + 3.6, xPW + 11.4, zP + 5.6, zP + 11.4, deck + 3.2, deck + 3.6, {0.22, 0.22, 0.23}, MET);
  for (double x : {32.0, 38.0, 44.0}) for (double z : {-14.0, -8.0, -2.0, 4.0}) table(x, z, deck, true);
  for (double x : {xPW + 4, xPW + 9}) for (double z : {zP + 14, zP + 19}) table(x, z, deck, true);
  for (const Pr& ab : between(-hx + 2, hx - 2, gearyFlights)) {  // :1699
    std::vector<double> cs = cuts(ab.first + 2, ab.second - 2, 9); cs.pop_back();
    for (double x : cs) gbox(out, f, x, x + 2.4, zP + 0.6, zP + 1.15, deck, deck + 0.46, PALE, GRAN);
  }
  { const double BZ[4][2] = {{-14, -10}, {14, -10}, {-14, 10}, {14, 10}};
    for (const auto& p : BZ) gbox(out, f, p[0] - 1.2, p[0] + 1.2, p[1] - 0.28, p[1] + 0.28, deck, deck + 0.46, PALE, GRAN); }
  for (double x : {-7.0, 0.0, 7.0}) {  // :1705
    const double z = zNE + STEPS + 1.2;
    gbox(out, f, x - 0.7, x + 0.7, z - 0.7, z + 0.7, TE, TE + 0.5, PALE, GRAN);
    gcol(out, f, x, z, TE + 0.5, TE + 16, 0.16, {0.9, 0.9, 0.89}, 8, 0.09, MET);
  }
  auto lamp = [&](double x, double z, double y) {  // :1715
    gcol(out, f, x, z, y, y + 0.4, 0.32, MAROON, 8, 0.24, MET);
    gcol(out, f, x, z, y + 0.4, y + 5.4, 0.16, MAROON, 8, 0.12, MET);
    const double HR[2][2] = {{4.1, 0.5}, {4.9, 0.38}};
    for (const auto& hr : HR) {
      const double h = hr[0], r = hr[1];
      for (int k = 0; k < 4; k++) {
        const double ang = ((double)k / 4) * M_PI * 2 + (h > 4.5 ? M_PI / 4 : 0);
        gstrut(out, f, {x, y + h - 0.1, z}, {x + jsCos(ang) * r, y + h - 0.1, z + jsSin(ang) * r}, 0.04, 0.04, MAROON);
        gcol(out, f, x + jsCos(ang) * r, z + jsSin(ang) * r, y + h - 0.1, y + h + 0.24, 0.17, GLOBE, 8, 0.17, EMIT);
      }
    }
    gcol(out, f, x, z, y + 5.4, y + 5.75, 0.2, GLOBE, 8, 0.2, EMIT);
  };
  auto inAny = [](const std::vector<Pr>& v, double x) { for (const Pr& p : v) if (x > p.first - 1 && x < p.second + 1) return true; return false; };
  for (double x : cuts(-42, 46, 14)) if (!inAny(gearyFlights, x)) lamp(x, zP + 2.6, deck);
  for (double x : cuts(xSplit + 4, xPE - 4, 14)) if (!inAny(eastCuts, x)) lamp(x, zNE - 1.5, deck);
  for (double z : {zP + 4, zP + 18}) { lamp(xPW + 1.5, z, deck); lamp(xPE - 1.5, z, deck); }
  for (double x : {-50.0, -30.0}) lamp(x, zNW + STEPS + 1.5, TW);
}

// ---- :1741 westinTower
inline void westinTower(MeshBuilder& out, const Fit& fit) {
  const Ring ring = towerRing(fit);
  const double H = fit.height > 90 && fit.height < 150 ? fit.height : 120;
  const Rgb TAUPE{0.5, 0.47, 0.42}, TAN{0.62, 0.56, 0.45};
  TowerSpec sp; sp.height = H;
  BaseSpec b; b.height = 9; b.face = F(FaceKind::curtain, "granite", {0.36, 0.33, 0.3}, Rgb{0.18, 0.2, 0.22}, 3.2, NAN, 4.5); sp.base = b;
  TowerFace t1 = F(FaceKind::fins, "concrete", TAN, Rgb{0.2, 0.2, 0.2}, 1.5, 0.45, 3.4); t1.depth = 0.5;
  sp.tiers = {T(H - 12, F(FaceKind::bands, "concrete", TAUPE, Rgb{0.13, 0.14, 0.16}, NAN, 0.5, 3.2)), T(H - 1.8, t1), Tc(H, F(FaceKind::blank, "concrete", TAN), 1.2, 0.9, TAN)};
  sp.roof = Rgb{0.42, 0.42, 0.42};
  tower(out, fit, sp);
  for (const P2& p : ring) prism(out, p.x, p.z, 9, H - 1.8, 2.2, 10, TAUPE, surfaceTag("concrete"));
  struct E { P2 a, b; double L; };
  std::vector<E> es;
  for (size_t i = 0; i < ring.size(); i++) { const P2 a = ring[i], bb = ring[(i + 1) % ring.size()]; es.push_back({a, bb, hyp(bb.x - a.x, bb.z - a.z)}); }
  double longest = -INFINITY;
  for (const E& e : es) longest = jsMax(longest, e.L);
  for (const E& e : es) {
    if (e.L < longest * 0.75) continue;
    const double tx = (e.b.x - e.a.x) / e.L, tz = (e.b.z - e.a.z) / e.L;
    const double nx = tz, nz = -tx;
    const double mx = (e.a.x + e.b.x) / 2, mz = (e.a.z + e.b.z) / 2;
    const double w = 3.2, d = 1.4;
    auto P = [&](double u, double v, double y) -> V3 { return {mx + tx * u + nx * v, y, mz + tz * u + nz * v}; };
    const double y0 = 9, y1 = H - 12;
    const Rgb GL{0.1, 0.13, 0.17};
    out.quad({P(-w, d, y0), P(w, d, y0), P(w, d, y1), P(-w, d, y1)}, {nx, 0, nz}, UVQ, GL, surfaceTag("glass"));
    for (int sgn : {-1, 1}) out.quad({P(sgn * w, 0, y0), P(sgn * w, d, y0), P(sgn * w, d, y1), P(sgn * w, 0, y1)}, {tx * sgn, 0, tz * sgn}, UVQ, GL, surfaceTag("glass"));
    const double CAB[2][2] = {{-1.4, H * 0.3}, {1.4, H * 0.62}};
    for (const auto& c : CAB) {
      const double u = c[0], y = c[1];
      out.quad({P(u - 1, d + 0.02, y), P(u + 1, d + 0.02, y), P(u + 1, d + 0.02, y + 2.6), P(u - 1, d + 0.02, y + 2.6)}, {nx, 0, nz}, UVQ, Rgb{0.95, 0.85, 0.6}, EMIT);
    }
  }
}

// ---- dispatch
inline const std::vector<std::string>& keys() {
  static const std::vector<std::string> k = {"westinStFrancis", "westinTower", "macys", "fourFiftySutter", "grandHyatt", "marriottUnionSquare", "beaconGrand", "jwMarriott", "chancellorHotel", "saks", "tiffany", "appleUnionSquare", "neimanMarcus", "hallidieBuilding", "gumps", "hotelUnionSquare", "macysMens", "vcMorris", "gearyTheater", "gearyBillboardBlock", "unionSquarePlaza"};
  return k;
}
inline bool has(const std::string& key) { for (const auto& k : keys()) if (k == key) return true; return false; }
inline bool build(const std::string& key, MeshBuilder& out, const Fit& fit) {
  if (key == "westinStFrancis") westinStFrancis(out, fit);
  else if (key == "westinTower") westinTower(out, fit);
  else if (key == "macys") macys(out, fit);
  else if (key == "fourFiftySutter") fourFiftySutter(out, fit);
  else if (key == "grandHyatt") grandHyatt(out, fit);
  else if (key == "marriottUnionSquare") marriottUnionSquare(out, fit);
  else if (key == "beaconGrand") beaconGrand(out, fit);
  else if (key == "jwMarriott") jwMarriott(out, fit);
  else if (key == "chancellorHotel") chancellorHotel(out, fit);
  else if (key == "saks") saks(out, fit);
  else if (key == "tiffany") tiffany(out, fit);
  else if (key == "appleUnionSquare") appleUnionSquare(out, fit);
  else if (key == "neimanMarcus") neimanMarcus(out, fit);
  else if (key == "hallidieBuilding") hallidieBuilding(out, fit);
  else if (key == "gumps") gumps(out, fit);
  else if (key == "hotelUnionSquare") hotelUnionSquare(out, fit);
  else if (key == "macysMens") macysMens(out, fit);
  else if (key == "vcMorris") vcMorris(out, fit);
  else if (key == "gearyTheater") gearyTheater(out, fit);
  else if (key == "gearyBillboardBlock") gearyBillboardBlock(out, fit);
  else if (key == "unionSquarePlaza") unionSquarePlaza(out, fit);
  else return false;
  return true;
}

}  // namespace sf_union_square_ts
}  // namespace geo
