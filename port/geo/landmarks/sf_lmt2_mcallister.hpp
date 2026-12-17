// lmT2: sf/civic/mcallister.ts (mcallisterTower, mcallisterWing). Line-by-line; `// mcallister.ts:N` tags.
#pragma once
#include <algorithm>
#include <array>
#include <cmath>
#include <optional>
#include <string>
#include <vector>
#include "sf_lmt2_common.hpp"

namespace geo {
namespace lmt2 {
namespace mcallister_ts {

inline const Rgb BRICK = {0.7, 0.675, 0.63}, BASE = {0.66, 0.635, 0.59}, TRIM = {0.83, 0.79, 0.7}, PLINTH = {0.56, 0.54, 0.5};
inline const Rgb SPANDREL = {0.42, 0.4, 0.37}, GLASS = {0.13, 0.15, 0.18}, OPENING = {0.1, 0.1, 0.11}, ROOF = {0.46, 0.44, 0.41}, METAL = {0.72, 0.72, 0.72};
inline double T_BRICK() { return surfaceTag("brick"); }
inline double T_STONE() { return surfaceTag("ashlar"); }
inline double T_GLASS() { return surfaceTag("glass"); }
inline double T_GRANITE() { return surfaceTag("granite"); }
inline const std::array<V2, 4> UV4 = {{{0, 0}, {1, 0}, {1, 1}, {0, 1}}};

constexpr double GROUND = 8.6, D = 0.42, WING_H = 56, BASE_H = 24, TOWER_H = 114, SHAFT = 96;  // mcallister.ts:~25

enum PartKey { K_TOWER, K_NORTH, K_SOUTH, K_BASE };
struct Part { PartKey key; double h; std::vector<std::array<double, 2>> ring; };
inline const std::vector<Part>& PARTS() {  // mcallister.ts:~35
  static const std::vector<Part> P = {
    {K_TOWER, TOWER_H, {{208.6, -1.7}, {209.6, -8.1}, {212.3, -24.3}, {234.4, -20.8}, {230.8, 2.0}, {214.8, -0.6}}},
    {K_NORTH, WING_H, {{214.8, -0.6}, {212.1, 18.1}, {227.9, 20.6}, {230.8, 2.0}}},
    {K_BASE, BASE_H, {{212.1, 18.1}, {186.6, 14.1}, {190.6, -11.3}, {209.6, -8.1}, {208.6, -1.7}, {214.8, -0.6}}},
    {K_SOUTH, WING_H, {{209.6, -8.1}, {212.3, -24.3}, {193.1, -27.3}, {190.6, -11.3}}},
  };
  return P;
}
inline const char* keyName(PartKey k) { return k == K_TOWER ? "tower" : k == K_NORTH ? "north" : k == K_SOUTH ? "south" : "base"; }
inline const std::vector<std::array<double, 2>> STREETS = {{193.1, -27.3}, {234.4, -20.8}, {227.9, 20.6}};

// mcallister.ts:~55
inline bool onStreet(const P2& a, const P2& b, const Ring& st) {
  auto d = [](const P2& p, const P2& c, const P2& e) -> double {
    const double L2 = jsOr1((e.x - c.x) * (e.x - c.x) + (e.z - c.z) * (e.z - c.z));
    const double t = jsMax(0, jsMin(1, ((p.x - c.x) * (e.x - c.x) + (p.z - c.z) * (e.z - c.z)) / L2));
    return jsHypot({c.x + (e.x - c.x) * t - p.x, c.z + (e.z - c.z) * t - p.z});
  };
  for (size_t i = 0; i + 1 < st.size(); i++) if (d(a, st[i], st[i + 1]) < 0.6 && d(b, st[i], st[i + 1]) < 0.6) return true;
  return false;
}

inline double area2(const Ring& r) {
  double s = 0;
  for (size_t i = 0; i < r.size(); i++) { const P2 q = r[(i + 1) % r.size()]; s = s + (r[i].x * q.z - q.x * r[i].z); }
  return s;
}
inline Ring ccw(const Ring& r) {
  if ((area2)(r) >= 0) return r;
  Ring o = r;
  std::reverse(o.begin(), o.end());
  return o;
}
inline P2 areaCentroid(const Ring& r) {
  double a = 0, cx = 0, cz = 0;
  for (size_t i = 0; i < r.size(); i++) {
    const P2 p = r[i], q = r[(i + 1) % r.size()];
    const double c = p.x * q.z - q.x * p.z;
    a += c; cx += (p.x + q.x) * c; cz += (p.z + q.z) * c;
  }
  if (std::fabs(a) < 1e-6) {
    double sx = 0, sz = 0;
    for (const P2& p : r) sx += p.x;
    for (const P2& p : r) sz += p.z;
    return {sx / r.size(), sz / r.size()};
  }
  return {cx / (3 * a), cz / (3 * a)};
}

struct Located { int self; std::vector<Ring> rings; Ring streets; };
inline std::vector<Ring> worldRings(bool mirror) {
  std::vector<Ring> world;
  for (const Part& p : PARTS()) {
    Ring r;
    for (const auto& xz : p.ring) r.push_back({xz[0], mirror ? -xz[1] : xz[1]});
    world.push_back(ccw(r));
  }
  return world;
}

// mcallister.ts:~85
inline std::optional<Located> locate(const Fit& fit, const std::vector<PartKey>& keys) {
  if (!(fit.ring && fit.ring->size() >= 3)) return std::nullopt;
  const Ring q = ccw(*fit.ring);
  const P2 cq = areaCentroid(q);
  bool have = false;
  double bestErr = 0, bestTh = 0;
  int bestSelf = 0;
  bool bestMirror = false;
  for (const bool mirror : {false, true}) {
    const std::vector<Ring> world = worldRings(mirror);
    for (size_t s = 0; s < PARTS().size(); s++) {
      if (std::find(keys.begin(), keys.end(), PARTS()[s].key) == keys.end()) continue;
      const P2 cp = areaCentroid(world[s]);
      Ring rel;
      for (const P2& p : world[s]) rel.push_back({p.x - cp.x, p.z - cp.z});
      auto score = [&](double th) -> double {
        const double c = jsCos(th), sn = jsSin(th);
        Ring m;
        for (const P2& p : rel) m.push_back({cq.x + p.x * c - p.z * sn, cq.z + p.x * sn + p.z * c});
        double worst = 0;
        for (const P2& v : q) {
          double mn = INFINITY;
          for (const P2& w : m) mn = jsMin(mn, jsHypot({w.x - v.x, w.z - v.z}));
          worst = jsMax(worst, mn);
        }
        for (const P2& w : m) {
          double nearD = INFINITY;
          for (size_t i = 0; i < q.size(); i++) {
            const P2 a = q[i], b = q[(i + 1) % q.size()];
            const double L2 = jsOr1((b.x - a.x) * (b.x - a.x) + (b.z - a.z) * (b.z - a.z));
            const double t = jsMax(0, jsMin(1, ((w.x - a.x) * (b.x - a.x) + (w.z - a.z) * (b.z - a.z)) / L2));
            nearD = jsMin(nearD, jsHypot({a.x + (b.x - a.x) * t - w.x, a.z + (b.z - a.z) * t - w.z}));
          }
          worst = jsMax(worst, nearD);
        }
        return worst;
      };
      double bt = 0, be = INFINITY;
      for (int k = 0; k < 720; k++) { const double th = ((double)k / 720) * M_PI * 2; const double e = score(th); if (e < be) { be = e; bt = th; } }
      for (int k = -10; k <= 10; k++) { const double th = bt + k * 0.0005 * M_PI * 2 / 1; const double e = score(th); if (e < be) { be = e; bt = th; } }
      if (!have || be < bestErr) { have = true; bestErr = be; bestSelf = (int)s; bestMirror = mirror; bestTh = bt; }
    }
  }
  if (!have || bestErr > 1.5) return std::nullopt;
  const std::vector<Ring> world = worldRings(bestMirror);
  const P2 cp = areaCentroid(world[bestSelf]);
  const double c = jsCos(bestTh), sn = jsSin(bestTh);
  auto move = [&](const P2& p) -> P2 {
    const double x = p.x - cp.x, z = p.z - cp.z;
    return {cq.x + x * c - z * sn, cq.z + x * sn + z * c};
  };
  Located L;
  L.self = bestSelf;
  for (const Ring& r : world) { Ring o; for (const P2& p : r) o.push_back(move(p)); L.rings.push_back(o); }
  for (const auto& xz : STREETS) L.streets.push_back(move({xz[0], bestMirror ? -xz[1] : xz[1]}));
  return L;
}

// mcallister.ts:~140
inline std::vector<double> neighbours(const std::vector<Ring>& rings, int self) {
  const Ring& r = rings[self];
  std::vector<double> res;
  for (size_t i = 0; i < r.size(); i++) {
    const P2 a = r[i];
    const P2 b = r[(i + 1) % r.size()];
    double h = 0;
    for (size_t j = 0; j < rings.size(); j++) {
      if ((int)j == self) continue;
      const Ring& o = rings[j];
      for (size_t k = 0; k < o.size(); k++) {
        const P2 c = o[k], d = o[(k + 1) % o.size()];
        if (jsHypot({c.x - b.x, c.z - b.z}) < 0.4 && jsHypot({d.x - a.x, d.z - a.z}) < 0.4) h = jsMax(h, PARTS()[j].h);
      }
    }
    res.push_back(h);
  }
  return res;
}

// mcallister.ts:~160 drawing on one straight wall
struct Wall {
  MeshBuilder& out;
  P2 a;
  double L, tx, tz, nx, nz;
  Wall(MeshBuilder& o, const P2& a_, const P2& b) : out(o), a(a_) {
    L = jsHypot({b.x - a.x, b.z - a.z});
    tx = (b.x - a.x) / jsOr1(L);
    tz = (b.z - a.z) / jsOr1(L);
    nx = tz;
    nz = -tx;
  }
  V3 P(double u, double y, double o) const { return {a.x + tx * u + nx * o, y, a.z + tz * u + nz * o}; }
  void rect(double u0, double u1, double y0, double y1, double o, const Rgb& c, double tag, const std::array<V2, 4>* uv = nullptr) {
    if (u1 - u0 < 0.01 || y1 - y0 < 0.01) return;
    out.quad({{P(u0, y0, o), P(u1, y0, o), P(u1, y1, o), P(u0, y1, o)}}, {nx, 0, nz}, uv ? *uv : UV4, c, tag);
  }
  void fan(const std::vector<std::array<double, 2>>& pts, double o, const Rgb& c, double tag) {
    for (size_t i = 1; i + 1 < pts.size(); i += 2) {
      const auto& p3 = pts[std::min(i + 2, pts.size() - 1)];
      out.quad({{P(pts[0][0], pts[0][1], o), P(pts[i][0], pts[i][1], o), P(pts[i + 1][0], pts[i + 1][1], o), P(p3[0], p3[1], o)}}, {nx, 0, nz}, UV4, c, tag);
    }
  }
  void cheek(double u, double y0, double y1, double o0, double o1, double s, const Rgb& c, double tag) {
    out.quad({{P(u, y0, o0), P(u, y0, o1), P(u, y1, o1), P(u, y1, o0)}}, {tx * s, 0, tz * s}, UV4, c, tag);
  }
  void flat(double u0, double u1, double y, double o0, double o1, bool up, const Rgb& c, double tag) {
    out.quad({{P(u0, y, o0), P(u1, y, o0), P(u1, y, o1), P(u0, y, o1)}}, {0, up ? 1.0 : -1.0, 0}, UV4, c, tag);
  }
  void band(double u0, double u1, double y0, double y1, double d, const Rgb& c, double tag, bool ch0, bool ch1) {
    rect(u0, u1, y0, y1, d, c, tag);
    flat(u0, u1, y1, 0, d, true, c, tag);
    flat(u0, u1, y0, 0, d, false, c, tag);
    if (ch0) cheek(u0, y0, y1, 0, d, -1, c, tag);
    if (ch1) cheek(u1, y0, y1, 0, d, 1, c, tag);
  }
  void pinnacle(double u, double y0, double w, double o0, double o1, double shaft, double cap, const Rgb& c) {
    const double u0 = u - w / 2, u1 = u + w / 2;
    const double y1 = y0 + shaft;
    rect(u0, u1, y0, y1, o1, c, T_STONE());
    cheek(u0, y0, y1, o0, o1, -1, c, T_STONE());
    cheek(u1, y0, y1, o0, o1, 1, c, T_STONE());
    out.quad({{P(u1, y0, o0), P(u0, y0, o0), P(u0, y1, o0), P(u1, y1, o0)}}, {-nx, 0, -nz}, UV4, c, T_STONE());
    const V3 apex = P(u, y1 + cap, (o0 + o1) / 2);
    const std::array<V3, 4> ring = {P(u0, y1, o1), P(u1, y1, o1), P(u1, y1, o0), P(u0, y1, o0)};
    const P2 mid = {(ring[0][0] + ring[2][0]) / 2, (ring[0][2] + ring[2][2]) / 2};
    for (int i = 0; i < 4; i++) {
      const V3 p = ring[i], q = ring[(i + 1) % 4];
      const double nx_ = (p[0] + q[0]) / 2 - mid.x, nz_ = (p[2] + q[2]) / 2 - mid.z;
      const double l = jsOr1(jsHypot({nx_, nz_}));
      out.quad({{p, q, apex, apex}}, {nx_ / l, 0.5, nz_ / l}, {{{0, 0}, {1, 0}, {0.5, 1}, {0.5, 1}}}, c, T_STONE());
    }
  }
};

// mcallister.ts:~225
inline std::vector<std::array<double, 2>> pointed(double c, double w, double y0, double ys) {
  const double r = w;
  std::vector<std::array<double, 2>> pts = {{c, (y0 + ys) / 2}, {c - w / 2, y0 + 0.001}, {c - w / 2, ys}};
  for (int k = 1; k <= 2; k++) {
    const double a = M_PI - ((double)k / 2) * (M_PI / 3);
    pts.push_back({c + w / 2 + jsCos(a) * r, ys + jsSin(a) * r});
  }
  for (int k = 1; k >= 0; k--) {
    const double a = ((double)k / 2) * (M_PI / 3);
    pts.push_back({c - w / 2 + jsCos(a) * r, ys + jsSin(a) * r});
  }
  pts.push_back({c + w / 2, y0 + 0.001});
  pts.push_back({c - w / 2, y0 + 0.001});
  return pts;
}

struct FaceOpts { bool street; bool corner0, corner1; bool ground, top; double floor, pitch, cornerW, pin; bool cornerWindows; };

// mcallister.ts:~255
inline void rear(Wall& w, double y0, double y1, const FaceOpts& f) {
  const double L = w.L;
  w.rect(0, L, y0, y1, 0, BRICK, T_BRICK());
  const double ys = f.ground ? GROUND : y0 + 0.5;
  const double ye = f.top ? y1 - 0.6 : y1 - 0.3;
  const double nf = jsMax(0, std::floor((ye - ys) / f.floor));
  const double nb = std::floor((L - 1.6) / 3.2);
  if (nf != 0 && nb > 0) {
    const double bw = (L - 1.6) / nb;
    for (int i = 0; i < nb; i++) {
      const double c = 0.8 + bw * (i + 0.5);
      for (int k = 0; k < nf; k++) {
        const double y = ys + k * f.floor;
        w.rect(c - 0.55, c + 0.55, y + 0.9, y + f.floor - 0.6, 0.03, GLASS, T_GLASS());
      }
    }
  }
  if (f.top) {
    const double PH = 0.9;
    w.rect(0, L, y1, y1 + PH, 0, BRICK, T_BRICK());
    const double back0 = f.corner0 ? 0.3 : 0;
    w.out.quad({{w.P(L, y1, -0.3), w.P(back0, y1, -0.3), w.P(back0, y1 + PH, -0.3), w.P(L, y1 + PH, -0.3)}}, {-w.nx, 0, -w.nz}, UV4, BRICK, T_BRICK());
    w.flat(back0, L, y1 + PH, -0.3, 0, true, TRIM, T_STONE());
  }
}

// mcallister.ts:~285
inline void face(MeshBuilder& out, const P2& a, const P2& b, double y0, double y1, const FaceOpts& f) {
  Wall w(out, a, b);
  const double L = w.L;
  if (L < 0.5) return;
  const double JOINT = 0.45;
  const double mS = f.corner0 ? jsMin(f.cornerW, L * 0.22) : JOINT;
  const double mE = f.corner1 ? jsMin(f.cornerW, L * 0.22) : JOINT;
  const double span = L - mS - mE;
  const double n = span < 1.6 ? 0 : jsMax(1, jsRound(span / f.pitch));
  const double pitch = n != 0 ? span / n : 0;
  const double sw = jsMin(1.4, pitch * 0.6);
  std::vector<std::array<double, 2>> strips;
  for (int i = 0; i < n; i++) { const double c = mS + pitch * (i + 0.5); strips.push_back({c - sw / 2, c + sw / 2}); }

  if (!f.street) { rear(w, y0, y1, f); return; }
  const double yb = f.ground ? GROUND : y0;
  const double PARA = 1.9;
  const double ys = f.ground ? GROUND + 0.9 : y0 + 0.45;
  const double ye = f.top ? y1 - PARA : y1 - 0.45;
  const double nf = jsMax(1, jsRound((ye - ys) / f.floor));
  const double fh = (ye - ys) / nf;

  if (n == 0) w.rect(0, L, yb, y1, 0, BRICK, T_BRICK());
  else {
    double u = 0;
    for (const auto& st : strips) {
      const double s0 = st[0], s1 = st[1];
      w.rect(u, s0, yb, y1, 0, BRICK, T_BRICK());
      w.rect(s0, s1, yb, ys, 0, BRICK, T_BRICK());
      w.rect(s0, s1, ye, y1, 0, BRICK, T_BRICK());
      u = s1;
    }
    w.rect(u, L, yb, y1, 0, BRICK, T_BRICK());
  }
  if (ye - ys > 1.5) {
    for (const auto& st : strips) {
      const double s0 = st[0], s1 = st[1];
      const std::array<V2, 4> guv = {{{0, 0}, {1, 0}, {1, nf}, {0, nf}}};
      w.rect(s0, s1, ys, ye, -D, GLASS, T_GLASS(), &guv);
      w.cheek(s0, ys, ye, -D, 0, 1, BRICK, T_BRICK());
      w.cheek(s1, ys, ye, -D, 0, -1, BRICK, T_BRICK());
      w.flat(s0, s1, ye, -D, 0, false, BRICK, T_BRICK());
      w.flat(s0, s1, ys, -D, 0, true, TRIM, T_STONE());
      for (int k = 1; k < nf; k++) w.rect(s0, s1, ys + k * fh - 0.6, ys + k * fh + 0.45, -D + 0.03, SPANDREL, T_BRICK());
      if (f.top) {
        const double c = (s0 + s1) / 2;
        const double hh = jsMin(1.3, fh * 0.45);
        w.fan({{s0, ye - hh}, {s0, ye}, {c, ye}, {c, ye}}, -D + 0.04, BRICK, T_BRICK());
        w.fan({{s1, ye - hh}, {c, ye}, {s1, ye}, {s1, ye}}, -D + 0.04, BRICK, T_BRICK());
      }
    }
  }
  if (f.cornerWindows && ye - ys > 3) {
    const struct { bool on; double m, at; } cw[2] = {{f.corner0, mS, mS / 2}, {f.corner1, mE, L - mE / 2}};
    for (const auto& c : cw) {
      if (!c.on || c.m < 1.8) continue;
      for (int k = 0; k < nf; k++) {
        const double y = ys + k * fh;
        w.rect(c.at - 0.48, c.at + 0.48, y + 0.55, y + fh - 0.55, 0.03, GLASS, T_GLASS());
      }
    }
  }

  if (f.ground) {
    w.rect(0, L, 0, GROUND, 0, BASE, T_BRICK());
    w.band(0, L, 0, 0.9, 0.14, PLINTH, T_GRANITE(), f.corner0, f.corner1);
    std::vector<double> arches;
    if (n != 0) { for (const auto& st : strips) arches.push_back((st[0] + st[1]) / 2); }
    else if (L > 3) arches.push_back(L / 2);
    const double aw = jsMin(2.3, (n != 0 ? pitch : L) * 0.78);
    const double apex = GROUND - 0.7;
    const double spring = apex - aw * 0.866;
    for (const double c : arches) {
      const double hood = aw + 0.5;
      w.fan(pointed(c, hood, 0.9, apex + 0.25 - hood * 0.866), 0.03, TRIM, T_STONE());
      w.fan(pointed(c, aw, 0.9, spring), 0.06, OPENING, T_GLASS());
      w.rect(c - aw / 2, c + aw / 2, spring - 2.2, spring - 1.95, 0.08, TRIM, T_STONE());
    }
    w.band(0, L, GROUND - 0.15, GROUND + 0.45, 0.3, TRIM, T_STONE(), f.corner0, f.corner1);
  }

  if (f.top) {
    const double ext = f.corner1 ? 0.22 : 0;
    w.band(0, L + ext, y1 - 1.0, y1 - 0.55, 0.22, TRIM, T_STONE(), false, f.corner1);
    const double PH = 1.0;
    w.rect(0, L, y1, y1 + PH, 0, BRICK, T_BRICK());
    const double back0 = f.corner0 ? 0.3 : 0;
    w.out.quad({{w.P(L, y1, -0.3), w.P(back0, y1, -0.3), w.P(back0, y1 + PH, -0.3), w.P(L, y1 + PH, -0.3)}}, {-w.nx, 0, -w.nz}, UV4, BRICK, T_BRICK());
    w.flat(back0, L, y1 + PH, -0.3, 0, true, TRIM, T_STONE());
    if (f.pin > 0) {
      std::vector<double> piers;
      for (size_t i = 0; i + 1 < strips.size(); i++) piers.push_back((strips[i][1] + strips[i + 1][0]) / 2);
      if (!strips.empty()) {
        if (f.corner0) piers.push_back(jsMax(0.5, strips[0][0] - 0.55));
        if (f.corner1) piers.push_back(jsMin(L - 0.5, strips.back()[1] + 0.55));
      }
      for (const double u : piers) w.pinnacle(u, y1 + PH, 0.75, -0.55, 0.12, f.pin * 0.6, f.pin * 0.4, TRIM);
      if (f.corner1) w.pinnacle(L - 0.55, y1 + PH, 1.1, -1.1, 0.0, f.pin * 0.75, f.pin * 0.55, TRIM);
    }
  }
}

// mcallister.ts:~395
inline bool collinear(const Ring& r, int i, int j) {
  const P2 a = r[i], b = r[(i + 1) % r.size()], c = r[j], d = r[(j + 1) % r.size()];
  const double t1 = jsAtan2(b.z - a.z, b.x - a.x), t2 = jsAtan2(d.z - c.z, d.x - c.x);
  double dd = std::fabs(t1 - t2);
  if (dd > M_PI) dd = 2 * M_PI - dd;
  return dd < 0.07;
}

struct PartOpts { double floor, pitch, cornerW, pin; bool cornerWindows; };
struct Run { int s, e; bool c0, c1; double y0, y1; };

// mcallister.ts:~410
inline void dressPart(MeshBuilder& out, const Ring& ring, const std::vector<double>& cover, const std::vector<bool>& street, double H, double top, const PartOpts& o) {
  const int N = (int)ring.size();
  // state: 0 out, 1 plain, 2 none
  auto state = [&](int i, double y) -> int { return cover[i] >= H ? 2 : y < cover[i] ? 1 : 0; };
  std::vector<double> breaks = {0, top};
  for (const double c : cover) if (c > 0 && c < top) breaks.push_back(c);
  std::sort(breaks.begin(), breaks.end());
  breaks.erase(std::unique(breaks.begin(), breaks.end()), breaks.end());
  std::vector<Run> runs;
  for (size_t bi = 0; bi + 1 < breaks.size(); bi++) {
    const double y0 = breaks[bi], y1 = breaks[bi + 1], ym = (y0 + y1) / 2;
    for (int i = 0; i < N; i++) {
      const int st = state(i, ym);
      if (st == 1) {
        const P2 pa = ring[i], pb = ring[(i + 1) % N];
        Wall(out, pa, pb).rect(0, jsHypot({pb.x - pa.x, pb.z - pa.z}), y0, y1, 0, BRICK, T_BRICK());
      }
    }
    auto exposed = [&](int i) -> bool { return state(((i % N) + N) % N, ym) == 0; };
    for (int i = 0; i < N; i++) {
      if (!exposed(i)) continue;
      const int p = (i - 1 + N) % N;
      if (exposed(p) && collinear(ring, p, i) && street[p] == street[i]) continue;
      int e = i;
      while (exposed((e + 1) % N) && collinear(ring, e, (e + 1) % N) && street[(e + 1) % N] == street[i] && (e + 1) % N != i) e = (e + 1) % N;
      const Run run = {i, e, exposed(p), exposed((e + 1) % N), y0, y1};
      Run* prev = nullptr;
      for (Run& r : runs) if (r.s == run.s && r.e == run.e && r.c0 == run.c0 && r.c1 == run.c1 && r.y1 == y0) { prev = &r; break; }
      if (prev) prev->y1 = y1;
      else runs.push_back(run);
    }
  }
  for (const Run& r : runs) {
    face(out, ring[r.s], ring[(r.e + 1) % N], r.y0, r.y1, FaceOpts{(bool)street[r.s], r.c0, r.c1, r.y0 == 0, r.y1 == top, o.floor, o.pitch, o.cornerW, o.pin, o.cornerWindows});
  }
  capPolygon(out, ring, top, ROOF, 0);
}

struct PartOf { Ring ring; std::vector<double> cover; std::vector<bool> street; std::string key; };
// mcallister.ts:~455
inline PartOf partOf(const Fit& fit, const std::vector<PartKey>& keys) {
  const auto at = locate(fit, keys);
  if (at) {
    const Ring& ring = at->rings[at->self];
    PartOf r;
    r.ring = ring;
    r.cover = neighbours(at->rings, at->self);
    for (size_t i = 0; i < ring.size(); i++) r.street.push_back(onStreet(ring[i], ring[(i + 1) % ring.size()], at->streets));
    r.key = keyName(PARTS()[at->self].key);
    return r;
  }
  PartOf r;
  if (fit.ring && fit.ring->size() >= 3) r.ring = ccw(simplifyRing(*fit.ring));
  else r.ring = ccw(Ring{{-fit.hx, -fit.hz}, {fit.hx, -fit.hz}, {fit.hx, fit.hz}, {-fit.hx, fit.hz}});
  r.cover.assign(r.ring.size(), 0);
  r.street.assign(r.ring.size(), true);
  r.key = "";
  return r;
}

// mcallister.ts:~470
inline Ring merged(const Ring& ring) {
  Ring keep;
  for (size_t i = 0; i < ring.size(); i++) if (!collinear(ring, (int)((i + ring.size() - 1) % ring.size()), (int)i)) keep.push_back(ring[i]);
  return keep.size() >= 3 ? keep : ring;
}

struct Notched { Ring ring; std::vector<bool> convex; };
// mcallister.ts:~475
inline Notched notched(const Ring& r, double c) {
  const int N = (int)r.size();
  Notched o;
  for (int i = 0; i < N; i++) {
    const P2 a = r[(i - 1 + N) % N], p = r[i], b = r[(i + 1) % N];
    const double li = jsHypot({p.x - a.x, p.z - a.z}), lo = jsHypot({b.x - p.x, b.z - p.z});
    const P2 ti = {(p.x - a.x) / li, (p.z - a.z) / li}, to = {(b.x - p.x) / lo, (b.z - p.z) / lo};
    const double cc = jsMin(jsMin(c, li * 0.4), lo * 0.4);
    if (ti.x * to.z - ti.z * to.x <= 0.2 || cc < 0.8) { o.ring.push_back(p); o.convex.push_back(ti.x * to.z - ti.z * to.x > 0); continue; }
    const P2 A = {p.x - ti.x * cc, p.z - ti.z * cc};
    o.ring.push_back(A);
    o.ring.push_back({A.x + to.x * cc, A.z + to.z * cc});
    o.ring.push_back({p.x + to.x * cc, p.z + to.z * cc});
    o.convex.push_back(true); o.convex.push_back(false); o.convex.push_back(true);
  }
  return o;
}

inline double nearH(double h, double want) { return (h > want * 0.85 && h < want * 1.15) ? h : want; }  // :~490

// mcallister.ts:~494 mcallisterTower
inline void mcallisterTower(MeshBuilder& out, const Fit& fit) {
  const double H = nearH(fit.height, TOWER_H);
  const double k = H / TOWER_H;
  const double shaft = SHAFT * k;
  const PartOf po = partOf(fit, {K_TOWER});
  const Ring& ring = po.ring;
  dressPart(out, ring, po.cover, std::vector<bool>(ring.size(), true), H, shaft, PartOpts{3.3, 2.35, 2.7, 1.7, true});
  const Ring plain = merged(ring);
  const struct { double notch, to; } stages[3] = {{2.6, 103}, {5.0, 109.5}, {7.2, TOWER_H}};
  double y = shaft;
  Ring tr = plain;
  for (const auto& st : stages) {
    const Notched nn = notched(plain, st.notch);
    tr = nn.ring;
    const double y1 = st.to * k;
    for (size_t i = 0; i < tr.size(); i++) {
      face(out, tr[i], tr[(i + 1) % tr.size()], y, y1, FaceOpts{true, (bool)nn.convex[i], (bool)nn.convex[(i + 1) % tr.size()], false, true, 3.3, 2.4, 1.4, 1.5, false});
    }
    capPolygon(out, tr, y1, ROOF, 0);
    y = y1;
  }
  double cx = 0, cz = 0;
  for (const P2& p : plain) { cx += p.x; cz += p.z; }
  cx /= plain.size(); cz /= plain.size();
  box(out, cx, y + 5, cz, 0.08, 5, 0.08, METAL, surfaceTag("metal"));
  const P2 e0 = {plain[1].x - plain[0].x, plain[1].z - plain[0].z};
  const double l0 = jsOr1(jsHypot({e0.x, e0.z}));
  Wall(out, P2{cx, cz}, P2{cx + (e0.x / l0) * 2.4, cz + (e0.z / l0) * 2.4}).rect(0, 2.4, y + 8.4, y + 9.9, 0, Rgb{0.68, 0.24, 0.2}, 0);
}

// mcallister.ts:~525 mcallisterWing
inline void mcallisterWing(MeshBuilder& out, const Fit& fit) {
  const PartOf po = partOf(fit, {K_NORTH, K_SOUTH, K_BASE});
  const double H = po.key == "base" ? BASE_H : !po.key.empty() ? WING_H : (fit.height != 0 ? fit.height : WING_H);
  dressPart(out, po.ring, po.cover, po.street, H, H, PartOpts{3.3, 2.35, 2.4, po.key == "base" ? 1.0 : 1.4, true});
}

}  // namespace mcallister_ts

inline bool buildMcallister(const std::string& key, MeshBuilder& out, const Fit& fit) {
  if (key == "mcallisterTower") { mcallister_ts::mcallisterTower(out, fit); return true; }
  if (key == "mcallisterWing") { mcallister_ts::mcallisterWing(out, fit); return true; }
  return false;
}
inline bool hasMcallister(const std::string& key) { return key == "mcallisterTower" || key == "mcallisterWing"; }

}  // namespace lmt2
}  // namespace geo
