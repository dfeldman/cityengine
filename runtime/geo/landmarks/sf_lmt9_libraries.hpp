// lmT9: sf/civic/libraries.ts (asianArtMuseum, mainLibrary). Line-by-line; `// libraries.ts:N` tags.
#pragma once
#include <algorithm>
#include "sf_lmt9_common.hpp"
#include "../avatarkit/jsmath.hpp"

namespace geo {
namespace lmt9 {
namespace lib_ts {

using V3 = geo::V3;
inline double Tgranite() { return surfaceTag("granite"); }
inline double Tashlar() { return surfaceTag("ashlar"); }
inline double Tmetal() { return surfaceTag("metal"); }
inline double Tglass() { return surfaceTag("glass"); }
inline double Tterra() { return surfaceTag("terracotta"); }
inline double Tconc() { return surfaceTag("concrete"); }

struct Frame { Ring ring; double angle, zF; };
// :57
inline Frame frameFor(const Fit& fit, double frontLen) {
  const Ring ring = (fit.ring && fit.ring->size() >= 3) ? *fit.ring : Ring{{-fit.hx, -fit.hz}, {fit.hx, -fit.hz}, {fit.hx, fit.hz}, {-fit.hx, fit.hz}};
  int best = -1;
  double score = 2.5;
  for (int i = 0; i < (int)ring.size(); i++) {
    const P2 a = ring[i], b = ring[(i + 1) % ring.size()];
    const double d = std::fabs(jsHypot({b.x - a.x, b.z - a.z}) - frontLen);
    if (d < score) { score = d; best = i; }
  }
  if (best < 0) {
    double s = -INFINITY;
    for (int i = 0; i < (int)ring.size(); i++) {
      const P2 a = ring[i], b = ring[(i + 1) % ring.size()];
      const double L = jsOr1(jsHypot({b.x - a.x, b.z - a.z}));
      const double nz = -(b.x - a.x) / L;
      const double v = -nz * L;
      if (v > s) { s = v; best = i; }
    }
  }
  const P2 a = ring[best], b = ring[(best + 1) % ring.size()];
  const double L = jsOr1(jsHypot({b.x - a.x, b.z - a.z}));
  const double tx = (b.x - a.x) / L, tz = (b.z - a.z) / L;
  const double dx = -tz, dz = tx;
  auto to = [&](const P2& p) -> P2 { return {p.x * tx + p.z * tz, p.x * dx + p.z * dz}; };
  Ring r;
  for (const P2& p : ring) r.push_back(to(p));
  return Frame{r, jsAtan2(dx, dz), to(a).z};
}
// :93
inline std::pair<double, double> spanAt(const Ring& ring, double z) {
  double lo = INFINITY, hi = -INFINITY;
  for (size_t i = 0; i < ring.size(); i++) {
    const P2 a = ring[i], b = ring[(i + 1) % ring.size()];
    if ((a.z - z) * (b.z - z) > 0 || a.z == b.z) continue;
    const double x = a.x + ((z - a.z) / (b.z - a.z)) * (b.x - a.x);
    lo = jsMin(lo, x); hi = jsMax(hi, x);
  }
  if (lo > hi) for (const P2& p : ring) { lo = jsMin(lo, p.x); hi = jsMax(hi, p.x); }
  return {lo, hi};
}
struct Rect { double x0, x1, z0, z1; };
// :111
inline std::vector<Rect> strips(const Ring& ring) {
  std::vector<double> zs;
  for (const P2& p : ring) zs.push_back(p.z);
  std::stable_sort(zs.begin(), zs.end());
  std::vector<double> cuts;
  for (const double z : zs) if (cuts.empty() || z - cuts.back() > 1.0) cuts.push_back(z);
  cuts.back() = zs.back();
  std::vector<Rect> res;
  for (size_t i = 0; i + 1 < cuts.size(); i++) {
    const auto xs = spanAt(ring, (cuts[i] + cuts[i + 1]) / 2);
    if (!res.empty() && std::fabs(res.back().x0 - xs.first) < 0.8 && std::fabs(res.back().x1 - xs.second) < 0.8) res.back().z1 = cuts[i + 1];
    else res.push_back({xs.first, xs.second, cuts[i], cuts[i + 1]});
  }
  return res;
}

inline void quad(MeshBuilder& q, const std::array<V3, 4>& p, const V3& n, const Rgb& c, double tag = 0) { q.quad(p, n, UVQ, c, tag); }
// :131
inline void blk(MeshBuilder& q, double x0, double x1, double y0, double y1, double z0, double z1, const Rgb& c, double tag = 0) {
  box(q, (x0 + x1) / 2, (y0 + y1) / 2, (z0 + z1) / 2, std::fabs(x1 - x0) / 2, std::fabs(y1 - y0) / 2, std::fabs(z1 - z0) / 2, c, tag);
}
struct Wall { char axis; double plane; int s; };
inline V3 P(const Wall& w, double t, double y, double o) { return w.axis == 'z' ? V3{t, y, w.plane + w.s * o} : V3{w.plane + w.s * o, y, t}; }
inline V3 N(const Wall& w) { return w.axis == 'z' ? V3{0, 0, (double)w.s} : V3{(double)w.s, 0, 0}; }
// :145
inline void pnl(MeshBuilder& q, const Wall& w, double t0, double t1, double y0, double y1, double o, const Rgb& c, double tag = 0) {
  quad(q, {P(w, t0, y0, o), P(w, t1, y0, o), P(w, t1, y1, o), P(w, t0, y1, o)}, N(w), c, tag);
}
// :150
inline void onWall(MeshBuilder& q, const Wall& w, double t0, double t1, double y0, double y1, double o0, double o1, const Rgb& c, double tag = 0) {
  const V3 a = P(w, t0, y0, o0), b = P(w, t1, y1, o1);
  blk(q, jsMin(a[0], b[0]), jsMax(a[0], b[0]), y0, y1, jsMin(a[2], b[2]), jsMax(a[2], b[2]), c, tag);
}
// :157
inline void arch(MeshBuilder& q, const Wall& w, double t, double y0, double wd, double h, double o, const Rgb& c, double tag = 0) {
  const double r = wd / 2;
  const double cy = y0 + h - r;
  pnl(q, w, t - r, t + r, y0, cy, o, c, tag);
  const int n = 6;
  for (int i = 0; i < n; i++) {
    const double a0 = ((double)i / n) * M_PI;
    const double a1 = ((double)(i + 1) / n) * M_PI;
    quad(q, {P(w, t, cy, o), P(w, t + jsCos(a0) * r, cy + jsSin(a0) * r, o), P(w, t + jsCos(a1) * r, cy + jsSin(a1) * r, o), P(w, t, cy, o)}, N(w), c, tag);
  }
}
// :170
inline void lettering(MeshBuilder& q, const Wall& w, double t0, double t1, double y0, double h, double o, const Rgb& c, double seed) {
  const double pitch = h * 0.85;
  double s = seed;
  for (double t = t0; t < t1 - pitch * 0.6; t += pitch) {
    s = std::fmod(s * 9301 + 49297, 233280);
    if (s / 233280 < 0.14) continue;
    pnl(q, w, t + pitch * 0.12, t + pitch * 0.78, y0, y0 + h, o, c);
  }
}
// :181
inline void prismPoly(MeshBuilder& q, const Ring& pts, double y0, double y1, const Rgb& c, double tag, const Rgb& top) {
  for (size_t i = 0; i < pts.size(); i++) {
    const P2 a = pts[i], b = pts[(i + 1) % pts.size()];
    const double L = jsOr1(jsHypot({b.x - a.x, b.z - a.z}));
    quad(q, {V3{a.x, y0, a.z}, V3{b.x, y0, b.z}, V3{b.x, y1, b.z}, V3{a.x, y1, a.z}}, V3{(b.z - a.z) / L, 0, -(b.x - a.x) / L}, c, tag);
  }
  capPolygon(q, pts, y1, top, tag);
}
// :192
inline void lamp(MeshBuilder& q, double x, double z, double y, double h) {
  const Rgb IRON{0.13, 0.14, 0.15};
  prism(q, x, z, y, y + 0.6, 0.22, 6, IRON, Tmetal(), 0.16);
  prism(q, x, z, y + 0.6, y + h, 0.08, 6, IRON, Tmetal(), 0.06, false);
  blk(q, x - 0.22, x + 0.22, y + h, y + h + 0.6, z - 0.22, z + 0.22, Rgb{1, 0.88, 0.6}, 0.5);
  prism(q, x, z, y + h + 0.6, y + h + 0.85, 0.3, 4, IRON, Tmetal(), 0.04);
}
// parts.ts railing (kinds 'glass' and 'posts' only)
inline void railing(MeshBuilder& out, const std::vector<P2>& pl, double y, const std::string& kind, double height = 1.05) {
  if (pl.size() < 2) return;
  const double h = jsMax(0.3, height);
  const Rgb DARKRAIL{0.17, 0.18, 0.21};
  const double mtag = surfaceTag("metal");
  const double cap = 0.05;
  for (size_t i = 0; i + 1 < pl.size(); i++) {
    const P2 a = pl[i], b = pl[i + 1];
    const double L = jsHypot({b.x - a.x, b.z - a.z});
    if (L < 0.05) continue;
    const double tx = (b.x - a.x) / L, tz = (b.z - a.z) / L;
    const double heading = jsAtan2(tz, -tx);
    boxAlong(out, (a.x + b.x) / 2, y + h - cap / 2, (a.z + b.z) / 2, L / 2, cap / 2, 0.045, heading, DARKRAIL, mtag);
    if (kind == "glass") {
      const double t = 0.03;
      boxAlong(out, (a.x + b.x) / 2, y + (h - cap) / 2 + 0.04, (a.z + b.z) / 2, L / 2 - 0.02, (h - cap) / 2 - 0.04, t / 2, heading, Rgb{0.56, 0.66, 0.7}, surfaceTag("glass"));
    }
    const double n = jsMax(1, jsRound(L / 1.5));
    for (int k = 0; k <= n; k++) {
      const double u = (k / n) * L;
      boxAlong(out, a.x + tx * u, y + (h - cap) / 2, a.z + tz * u, 0.035, (h - cap) / 2, 0.035, heading, DARKRAIL, mtag);
    }
  }
}

struct AAMc { Rgb granite{0.83, 0.82, 0.78}, rustic{0.77, 0.76, 0.72}, trim{0.87, 0.86, 0.82}, shade{0.56, 0.56, 0.54}, groove{0.5, 0.5, 0.48}, dark{0.17, 0.18, 0.2}, roof{0.58, 0.6, 0.61}, pale{0.87, 0.86, 0.82}, tiles{0.88, 0.88, 0.86}, bayGlass{0.42, 0.5, 0.54}; };
inline const AAMc AAM;
constexpr double Yb = 10, Ybelt = 10.8, YcolTop = 20.3, Yent = 22.2, Yattic = 24.0, Ycornice = 25.8;

// :218
inline void asianArtMuseum(MeshBuilder& out, const Fit& fit) {
  const Frame F = frameFor(fit, 29.9);
  MeshBuilder q;
  const double zF = F.zF;
  std::vector<Rect> all = strips(F.ring);
  const double zBack = zF + 69.7;
  // TS: main shares its Rect objects with `all`, so clipping z1 below also clips them before `rear` is filtered
  std::vector<Rect> main;
  for (Rect& r : all) if (r.z0 < zBack - 1) { r.z1 = jsMin(r.z1, zBack); main.push_back(r); }
  std::vector<Rect> rear;
  for (const Rect& r : all) if (r.z1 > zBack + 1) { Rect c = r; c.z0 = jsMax(r.z0, zBack); rear.push_back(c); }
  const Rect front = main[0];
  const double xN = front.x0, xS = front.x1;
  const double xc = (xN + xS) / 2;
  const double LH = 17.2;

  for (const Rect& r : main) {
    const bool isFront = &r == &main[0];
    blk(q, r.x0, r.x1, 0, Yb, r.z0, r.z1, AAM.rustic, Tashlar());
    blk(q, r.x0 - 0.3, r.x1 + 0.3, Yb, Ybelt, r.z0 - (isFront ? 0.3 : 0), r.z1, AAM.trim, Tashlar());
    if (isFront) {
      blk(q, r.x0, xc - LH, Ybelt, YcolTop, r.z0, r.z1, AAM.granite, Tashlar());
      blk(q, xc + LH, r.x1, Ybelt, YcolTop, r.z0, r.z1, AAM.granite, Tashlar());
      blk(q, xc - LH, xc + LH, Ybelt, YcolTop, zF + 3.2, r.z1, AAM.granite, Tashlar());
    } else blk(q, r.x0, r.x1, Ybelt, YcolTop, r.z0, r.z1, AAM.granite, Tashlar());
    blk(q, r.x0 - 0.15, r.x1 + 0.15, YcolTop, Yent, r.z0 - (isFront ? 0.15 : 0), r.z1, AAM.trim, Tashlar());
    blk(q, r.x0, r.x1, Yent, Yattic, r.z0, r.z1, AAM.granite, Tashlar());
    blk(q, r.x0 - 1.1, r.x1 + 1.1, Yattic + 0.55, Ycornice, r.z0 - (isFront ? 1.1 : 0), r.z1 + (r.z1 >= zBack - 0.5 ? 0.6 : 0), AAM.trim, Tashlar());
    blk(q, r.x0 - 0.5, r.x1 + 0.5, Yattic, Yattic + 0.55, r.z0 - (isFront ? 0.5 : 0), r.z1, AAM.trim, Tashlar());
    for (const int s : {-1, 1}) {
      const Wall w{'x', s < 0 ? r.x0 : r.x1, s};
      pnl(q, w, r.z0 + (isFront ? 0 : 0.2), r.z1, Yattic - 0.05, Yattic, 0.52, AAM.shade);
    }
  }
  const Rect* body = &main[0];
  for (const Rect& r : main) if (r.z1 - r.z0 > body->z1 - body->z0) body = &r;  // reduce: replaces only when strictly larger
  const double rx0 = jsMax(front.x0, body->x0) + 0.4;
  const double rx1 = jsMin(front.x1, body->x1) - 0.4;
  const double rz1 = body->z1 - 0.4;
  roof(q, rx0, rx1, zF + 0.4, rz1, Ycornice, 5.2, (rx1 - rx0) / 2 - 0.6, (rx1 - rx0) / 2 - 2, AAM.roof);
  auto crest = [&](const Wall& w, double t0, double t1) {
    const double n = jsMax(2, jsRound((t1 - t0) / 1.5));
    for (int k = 0; k <= n; k++) {
      const double t = t0 + ((t1 - t0) * k) / n;
      quad(q, {P(w, t - 0.32, Ycornice, 0.9), P(w, t + 0.32, Ycornice, 0.9), P(w, t, Ycornice + 0.62, 0.9), P(w, t, Ycornice + 0.62, 0.9)}, N(w), AAM.trim, Tashlar());
    }
  };
  crest(Wall{'z', zF, -1}, xN - 0.8, xS + 0.8);
  for (const Rect& r : main) {
    crest(Wall{'x', r.x0, -1}, r.z0, r.z1);
    crest(Wall{'x', r.x1, 1}, r.z0, r.z1);
  }
  EntablatureOpts eo; eo.colour = AAM.trim; eo.tag = Tashlar(); eo.frieze = "modillion";
  entablature(q, {xN - 0.5, zF}, {xS + 0.5, zF}, Yattic - 0.2, 1.4, 0.55, 0, eo);
  for (const Rect& r : main) {
    entablature(q, {r.x0, r.z1}, {r.x0, r.z0}, Yattic - 0.2, 1.4, 0.55, 0, eo);
    entablature(q, {r.x1, r.z0}, {r.x1, r.z1}, Yattic - 0.2, 1.4, 0.55, 0, eo);
  }

  const Wall fw{'z', zF, -1};
  for (double y = 1.9; y < Yb - 0.3; y += 0.9) pnl(q, fw, xN, xS, y, y + 0.07, 0.02, AAM.groove);
  for (const int k : {-1, 0, 1}) {
    const double x = xc + k * 6.8;
    pnl(q, fw, x - 1.9, x + 1.9, 0.9, 7.1, 0.06, AAM.trim, Tashlar());
    pnl(q, fw, x - 1.4, x + 1.4, 0.9, 6.0, 0.1, AAM.dark);
    onWall(q, fw, x - 2.3, x + 2.3, 7.1, 7.7, 0, 0.55, AAM.trim, Tashlar());
  }
  for (const int s : {-1, 1}) {
    const double x = xc + s * (LH + (xS - xc - LH) / 2);
    pnl(q, fw, x - 1.2, x + 1.2, 3.4, 6.3, 0.06, AAM.trim, Tashlar());
    pnl(q, fw, x - 0.9, x + 0.9, 3.6, 6.1, 0.1, AAM.dark);
  }
  auto pav = [&](const Wall& w, double t) {
    arch(q, w, t, Ybelt + 0.5, 3.9, 8.4, 0.05, AAM.trim, Tashlar());
    arch(q, w, t, Ybelt + 0.8, 3.0, 7.8, 0.09, AAM.dark);
    onWall(q, w, t - 2.2, t + 2.2, Ybelt, Ybelt + 0.9, 0, 0.6, AAM.trim, Tashlar());
    for (const double d : {-1.3, 1.3}) pnl(q, w, t + d - 0.45, t + d + 0.45, Yent + 0.4, Yent + 1.4, 0.05, AAM.dark);
  };
  for (const int s : {-1, 1}) pav(fw, xc + s * (LH + (xS - xc - LH) / 2));
  const Wall bw{'z', zF + 3.2, -1};
  pnl(q, bw, xc - LH, xc + LH, Ybelt, YcolTop, 0.02, AAM.shade, Tashlar());
  const Rgb BANNERS[5] = {{0.62, 0.2, 0.22}, {0.82, 0.74, 0.55}, {0.3, 0.33, 0.42}, {0.72, 0.68, 0.6}, {0.68, 0.52, 0.3}};
  const double bayX[5] = {-13.3, -6.8, 0, 6.8, 13.3};
  for (int i = 0; i < 5; i++) {
    const double x = xc + bayX[i];
    pnl(q, bw, x - 2.0, x + 2.0, Ybelt + 1.2, YcolTop - 0.6, 0.05, AAM.dark);
    pnl(q, bw, x - 1.5, x + 1.5, Ybelt + 2.2, YcolTop - 1.4, 0.2, BANNERS[i]);
  }
  const double colX[10] = {-16.4, -10.9, -9.5, -4.1, -2.7, 2.7, 4.1, 9.5, 10.9, 16.4};
  for (int i = 0; i < 9; i++) {
    const double a = xc + colX[i] + 0.6;
    const double b = xc + colX[i + 1] - 0.6;
    if (b - a < 1) continue;
    blk(q, a, b, Ybelt, Ybelt + 1.1, zF + 0.6, zF + 1.1, AAM.trim, Tashlar());
    pnl(q, Wall{'z', zF + 0.6, -1}, a + 0.2, b - 0.2, Ybelt + 0.2, Ybelt + 0.85, 0.01, AAM.shade);
  }
  for (const double cx : colX) {
    ColumnOpts co; co.order = ColumnOrder::ionic; co.tier = ColumnTier::near; co.heading = M_PI; co.tag = Tashlar();
    column(q, xc + cx, zF + 0.85, Ybelt, YcolTop, 0.52, AAM.granite, co);
  }
  lettering(q, fw, xc - 11, xc + 11, YcolTop + 1.05, 0.34, 0.17, Rgb{0.6, 0.6, 0.58}, 7);
  lettering(q, fw, xc - 14, xc + 14, YcolTop + 0.45, 0.3, 0.17, Rgb{0.6, 0.6, 0.58}, 11);
  const Rgb FLAGS[3] = {{0.75, 0.2, 0.22}, {0.2, 0.3, 0.6}, {0.85, 0.83, 0.78}};
  {
    const double dxs[3] = {-14, 0, 14};
    for (int i = 0; i < 3; i++) {
      const double x = xc + dxs[i];
      const double z = zF + 2.2;
      prism(q, x, z, Ycornice, Ycornice + 10, 0.09, 6, Rgb{0.88, 0.88, 0.86}, Tmetal(), 0.06);
      blk(q, x + 0.1, x + 2.0, Ycornice + 8.7, Ycornice + 9.9, z - 0.02, z + 0.02, FLAGS[i]);
    }
  }
  const double tz = zF - 3.6;
  const double ty = 0.9;
  blk(q, xc - LH - 1.6, xc + LH + 1.6, 0, ty, tz, zF, AAM.trim, Tgranite());
  { StairOpts so; so.anchor = "top"; so.riser = 0.15; so.colour = AAM.trim; so.material = "granite";
    stair(q, {xc - LH + 0.2, tz}, {xc + LH - 0.2, tz}, 0, ty, so); }
  for (const int s : {-1, 1}) {
    const double x = xc + s * (LH + 0.7);
    blk(q, x - 0.9, x + 0.9, 0, ty + 0.7, tz - 2.4, zF, AAM.granite, Tgranite());
  }
  for (const double dx : {-10.2, -3.4, 3.4, 10.2}) lamp(q, xc + dx, zF - 1.0, ty, 3.6);
  blk(q, xc + LH - 1.2, xc + LH + 1.2, ty, ty + 1.9, tz + 0.3, tz + 2.6, AAM.granite, Tgranite());
  prism(q, xc + LH, tz + 1.45, ty + 1.9, ty + 3.3, 0.55, 8, Rgb{0.24, 0.22, 0.18}, Tmetal(), 0.35);
  prism(q, xc + LH, tz + 1.45, ty + 3.3, ty + 3.8, 0.22, 6, Rgb{0.24, 0.22, 0.18}, Tmetal(), 0.16);

  for (const Rect& r : main) {
    const bool isFront = &r == &main[0];
    for (const int s : {-1, 1}) {
      const Wall w{'x', s < 0 ? r.x0 : r.x1, s};
      const double t0 = r.z0 + (isFront ? 0 : 0.3);
      const double t1 = r.z1 - 0.3;
      for (double y = 1.9; y < Yb - 0.3; y += 0.9) pnl(q, w, t0, t1, y, y + 0.07, 0.02, AAM.groove);
      if (isFront) { pav(w, (r.z0 + jsMin(r.z1, zF + 11)) / 2); continue; }
      const double n = jsMax(1, jsRound((t1 - t0) / 6.6));
      const double bay = (t1 - t0) / n;
      for (int i = 0; i < n; i++) {
        const double t = t0 + (i + 0.5) * bay;
        pnl(q, w, t - 0.9, t + 0.9, 3.4, 6.2, 0.06, AAM.dark);
        arch(q, w, t, Ybelt + 0.7, 2.9, 7.6, 0.05, AAM.trim, Tashlar());
        arch(q, w, t, Ybelt + 0.9, 2.3, 7.2, 0.09, AAM.dark);
        pnl(q, w, t - 0.55, t + 0.55, Yent + 0.4, Yent + 1.4, 0.05, AAM.dark);
        if (i > 0) onWall(q, w, t - bay / 2 - 0.45, t - bay / 2 + 0.45, Ybelt, YcolTop, 0, 0.18, AAM.trim, Tashlar());
      }
    }
  }
  const Rect back = main.back();
  const Wall bk{'z', back.z1, 1};
  {
    const double n = jsMax(1, jsRound((back.x1 - back.x0 - 4) / 7));
    for (int i = 0; i < n; i++) {
      const double t = back.x0 + 2 + ((i + 0.5) * (back.x1 - back.x0 - 4)) / n;
      arch(q, bk, t, Ybelt + 0.9, 2.3, 7.2, 0.05, AAM.dark);
      pnl(q, bk, t - 0.55, t + 0.55, Yent + 0.4, Yent + 1.4, 0.05, AAM.dark);
    }
  }

  if (!rear.empty()) {
    const Rect last = rear.back();
    double mnx = INFINITY;
    for (const Rect& r : rear) mnx = jsMin(mnx, r.x0);
    const double px0 = jsMax(last.x0, mnx);
    const double px1 = last.x1;
    const double pz0 = zBack, pz1 = last.z1;
    const double PL = 4.2, GL = 8.6, TOP = 14.5;
    blk(q, px0, px1, 0, PL, pz0, pz1, AAM.pale, Tashlar());
    blk(q, px0 + 0.4, px1 - 0.4, PL, GL, pz0, pz1 - 0.4, Rgb{0.5, 0.56, 0.6}, Tglass());
    blk(q, px0, px1, GL, TOP, pz0, pz1, AAM.tiles, Tterra());
    blk(q, px0 + 0.3, px1 - 0.3, TOP, TOP + 0.06, pz0 + 0.3, pz1 - 0.3, Rgb{0.6, 0.6, 0.6}, Tconc());
    blk(q, px0 - 0.15, px1 + 0.15, GL - 0.25, GL, pz0, pz1 + 0.15, AAM.pale, Tashlar());
    const Wall hy{'z', pz1, 1};
    const Wall mc{'x', px0, -1};
    { int k = 0;
      for (double y = GL; y < TOP - 0.3; y += 0.75, k++) {
        if (k % 2) continue;
        pnl(q, hy, px0, px1, y, y + 0.75, 0.05, Rgb{0.83, 0.83, 0.81}, Tterra());
        pnl(q, mc, pz0, pz1, y, y + 0.75, 0.05, Rgb{0.83, 0.83, 0.81}, Tterra());
      } }
    auto gem = [&](const Wall& w, double t) {
      const double d = 1.0, h0 = PL + 0.1, h1 = GL - 0.2;
      const std::array<V3, 4> a{P(w, t - 1.8, h0, 0), P(w, t, h0, d), P(w, t, h1, d), P(w, t - 1.8, h1, 0)};
      const std::array<V3, 4> b{P(w, t, h0, d), P(w, t + 1.8, h0, 0), P(w, t + 1.8, h1, 0), P(w, t, h1, d)};
      const V3 n = N(w);
      const Rgb g{0.6, 0.68, 0.72};
      const V3 tang = w.axis == 'z' ? V3{1, 0, 0} : V3{0, 0, 1};
      quad(q, a, V3{n[0] * 0.87 - tang[0] * 0.5, 0, n[2] * 0.87 - tang[2] * 0.5}, g, Tglass());
      quad(q, b, V3{n[0] * 0.87 + tang[0] * 0.5, 0, n[2] * 0.87 + tang[2] * 0.5}, g, Tglass());
      quad(q, {P(w, t - 1.8, h1, 0), P(w, t, h1, d), P(w, t + 1.8, h1, 0), P(w, t + 1.8, h1, 0)}, V3{0, 1, 0}, AAM.pale, Tashlar());
      quad(q, {P(w, t - 1.8, h0, 0), P(w, t + 1.8, h0, 0), P(w, t, h0, d), P(w, t, h0, d)}, V3{0, -1, 0}, AAM.pale, Tashlar());
    };
    for (double t = px0 + 3; t < px1 - 2.5; t += 5.2) gem(hy, t);
    for (double t = pz0 + 4; t < pz1 - 2.5; t += 5.2) gem(mc, t);
    const Rgb MURAL[6] = {{0.85, 0.3, 0.35}, {0.95, 0.75, 0.25}, {0.3, 0.6, 0.75}, {0.55, 0.35, 0.65}, {0.35, 0.7, 0.45}, {0.9, 0.5, 0.25}};
    for (int i = 0; i < 6; i++) pnl(q, mc, pz1 - 14 + i * 1.6, pz1 - 12.4 + i * 1.6, 0.9, 3.5, 0.04, MURAL[i]);
    railing(q, {{px0 + 0.3, pz0 + 0.5}, {px0 + 0.3, pz1 - 0.3}, {px1 - 0.3, pz1 - 0.3}, {px1 - 0.3, pz0 + 0.5}}, TOP, "glass");
    blk(q, px0 + 1.5, px0 + 9.5, TOP, TOP + 4.2, pz0 + 0.3, pz0 + 6, Rgb{0.45, 0.55, 0.6}, Tglass());
    blk(q, px0 + 1.3, px0 + 9.7, TOP + 4.2, TOP + 4.5, pz0 + 0.1, pz0 + 6.2, Rgb{0.35, 0.55, 0.52}, Tmetal());
    for (const Rect& r : rear) {
      if (r.x1 <= px1 + 1) continue;
      blk(q, px1, r.x1, 0, 5.5, r.z0, r.z1, AAM.granite, Tashlar());
      blk(q, px1 + 1.5, r.x1 - 2, 5.5, 19, r.z0, r.z1 - 3, Rgb{0.58, 0.6, 0.62}, Tmetal());
      for (const double dx : {2.5, 4.3, 6.1}) prism(q, px1 + dx + 1.5, r.z1 - 5, 19, 22, 0.75, 10, Rgb{0.62, 0.64, 0.66}, Tmetal(), 0.75);
    }
  }
  placed(out, q, F.angle, 0, 0);
}

struct MLc { Rgb granite{0.78, 0.785, 0.78}, panel{0.76, 0.775, 0.79}, light{0.85, 0.855, 0.86}, drum{0.84, 0.85, 0.86}, band{0.47, 0.49, 0.52}, frame{0.72, 0.73, 0.73}, glass{0.25, 0.28, 0.31}, mullion{0.66, 0.68, 0.69}, shade{0.55, 0.56, 0.56}, roof{0.6, 0.6, 0.6}, sky{0.36, 0.46, 0.52}; };
inline const MLc ML;
// :464
inline void gridWindow(MeshBuilder& q, const Wall& w, double t, double y0, double wd, double h, double o, int cols = 3, int rows = 4) {
  pnl(q, w, t - wd / 2 - 0.25, t + wd / 2 + 0.25, y0 - 0.25, y0 + h + 0.25, o, ML.frame, Tgranite());
  pnl(q, w, t - wd / 2, t + wd / 2, y0, y0 + h, o + 0.03, ML.glass);
  for (int i = 1; i < cols; i++) { const double tt = t - wd / 2 + (wd * i) / cols; pnl(q, w, tt - 0.07, tt + 0.07, y0, y0 + h, o + 0.06, ML.mullion); }
  for (int j = 1; j < rows; j++) { const double yy = y0 + (h * j) / rows; pnl(q, w, t - wd / 2, t + wd / 2, yy - 0.07, yy + 0.07, o + 0.06, ML.mullion); }
}
// :478
inline void framed(MeshBuilder& q, const Wall& w, double t, double y0, double wd, double h) {
  onWall(q, w, t - wd / 2 - 0.3, t + wd / 2 + 0.3, y0 - 0.3, y0 + h + 0.3, 0, 0.28, ML.light, Tgranite());
  pnl(q, w, t - wd / 2, t + wd / 2, y0, y0 + h, 0.3, ML.glass);
  pnl(q, w, t - 0.05, t + 0.05, y0, y0 + h, 0.32, ML.mullion);
}
constexpr double Lbase = 7.4, Lcornice = 26.4, Leaves = 27.2, Lattic = 32.6, Lslab = 33.2, Ltower = 39;
// :492
inline void civicFace(MeshBuilder& q, const Wall& w, double t0, double t1, double endW, int n, bool columns, bool doors, double seed) {
  const double c0 = t0 + endW, c1 = t1 - endW;
  const double bay = (c1 - c0) / n;
  const double E = 0.6;
  const double ends[2][2] = {{t0, c0}, {c1, t1}};
  for (const auto& ab : ends) {
    const double a = ab[0], b = ab[1];
    onWall(q, w, a, b, 0, Lcornice, 0, E, ML.granite, Tgranite());
    const double t = (a + b) / 2;
    gridWindow(q, w, t, 14.6, 3.6, 10.2, E + 0.02, 3, 7);
    gridWindow(q, w, t, 8.6, 3.0, 2.8, E + 0.02, 2, 1);
    pnl(q, w, t - 1.5, t + 1.5, 1.2, 5.0, E + 0.04, ML.glass);
  }
  pnl(q, w, c0, c1, Lbase + 0.6, Lcornice, 0.01, Rgb{0.72, 0.725, 0.72}, Tgranite());
  for (int i = 0; i < n; i++) {
    const double t = c0 + (i + 0.5) * bay;
    gridWindow(q, w, t, 12.8, jsMin(4.4, bay * 0.7), 12.6, 0.03, 4, 9);
    gridWindow(q, w, t, 8.6, jsMin(3.2, bay * 0.5), 2.8, 0.03, 2, 1);
    if (doors) gridWindow(q, w, t, 0.25, 3.8, 4.75, 0.04, 3, 2);
    else pnl(q, w, t - 1.4, t + 1.4, 1.2, 5.0, 0.04, ML.glass);
    if (i > 0) {
      const double tc = c0 + i * bay;
      if (columns) {
        const V3 p = P(w, tc, 0, 0.62);
        prism(q, p[0], p[2], 12.0, Lcornice, 0.58, 16, ML.light, Tgranite(), 0.58, false);
        prism(q, p[0], p[2], 11.4, 12.0, 0.75, 16, ML.light, Tgranite());
      } else onWall(q, w, tc - 0.5, tc + 0.5, Lbase + 1, Lcornice, 0, 0.35, ML.light, Tgranite());
    }
  }
  onWall(q, w, t0, t1, Lbase - 0.2, Lbase + 0.6, 0, 0.25, ML.light, Tgranite());
  lettering(q, w, c0 + bay * 0.6, c1 - bay * 0.6, Lbase + 0.02, 0.42, 0.27, ML.shade, seed);
  onWall(q, w, t0 - 0.6, t1 + 0.6, Lcornice, Leaves, 0, 0.7, ML.light, Tgranite());
}

// :527
inline void mainLibrary(MeshBuilder& out, const Fit& fit) {
  const Frame F = frameFor(fit, 30.4);
  MeshBuilder q;
  double xF = INFINITY, xG = -INFINITY, zH = -INFINITY;
  for (const P2& p : F.ring) { xF = jsMin(xF, p.x); xG = jsMax(xG, p.x); zH = jsMax(zH, p.z); }
  const double zF = F.zF;
  const double xc = (xF + xG) / 2;
  const double D = zH - zF;
  const double pod = jsMin(14, D * 0.13);
  const double towerW = 15, towerD = 19;
  const double zBody = zH - towerD;
  const Wall fulton{'x', xF, -1}, grove{'x', xG, 1}, larkin{'z', zF, -1};

  blk(q, xF, xG, 0, Leaves, zF, zBody, ML.granite, Tgranite());
  blk(q, xF + 1.2, xG, Leaves, Lattic, zF + 1.2, zBody, ML.granite, Tgranite());
  blk(q, xF - 0.6, xG + 0.25, Lattic, Lslab, zF - 0.6, zBody + 0.25, ML.light, Tgranite());
  blk(q, xF + 0.4, xG - 0.6, Lslab, Lslab + 0.08, zF + 0.4, zBody - 0.6, ML.roof, Tconc());
  {
    struct A { Wall w; double t0, t1; };
    const A as[2] = {{Wall{'z', zF + 1.2, -1}, xF + 2, xG - 1}, {Wall{'x', xF + 1.2, -1}, zF + 2, zBody - 1}};
    for (const A& a : as) {
      const double n = jsRound((a.t1 - a.t0) / 3.1);
      for (int i = 0; i < n; i++) {
        const double t = a.t0 + ((i + 0.5) * (a.t1 - a.t0)) / n;
        pnl(q, a.w, t - 0.7, t + 0.7, 28.6, 30.4, 0.04, ML.glass);
      }
    }
  }
  civicFace(q, larkin, xF, xG, 13, 5, true, true, 3);
  for (const double dx : {-9.3, -3.1, 3.1, 9.3}) lamp(q, xc + dx, zF - 2.2, 0, 4.2);
  const double fultonEnd = zBody;
  civicFace(q, fulton, zF, fultonEnd, 13, 9, false, false, 5);

  const double g0 = zF + 13, g1 = zBody;
  const double slotA = g1 - 6, slotB = g1 - 13, entrance = g1 - 26;
  onWall(q, grove, g0, g1, 11.4, 12.3, 0, 0.06, ML.band, Tmetal());
  onWall(q, grove, g0, g1, 24.9, 25.8, 0, 0.06, ML.band, Tmetal());
  onWall(q, grove, g0, g1, Lcornice + 0.3, Lcornice + 0.9, 0, 0.35, ML.light, Tgranite());
  {
    const double pitch = 4.6;
    const double n = std::floor((g1 - g0 - 2) / pitch);
    for (int i = 0; i < n; i++) {
      const double t = g0 + 1 + (i + 0.5) * pitch;
      if (std::fabs(t - slotA) < 2.6 || std::fabs(t - slotB) < 2.6) continue;
      const bool nearDoor = std::fabs(t - entrance) < 4.5;
      if (!nearDoor) pnl(q, grove, t - 1.7, t + 1.7, 1.0, 5.6, 0.04, ML.glass);
      for (const double y : {8.6, 13.4, 17.6, 21.8, 27.6}) {
        if (nearDoor && y < 13) continue;
        framed(q, grove, t, y, 2.5, 2.7);
      }
    }
  }
  for (const double t : {slotA, slotB}) {
    pnl(q, grove, t - 1.6, t + 1.6, 7.5, Lattic - 1, 0.02, Rgb{0.24, 0.26, 0.29});
    for (const int s : {-1, 1}) onWall(q, grove, t + s * 1.6 - 0.25, t + s * 1.6 + 0.25, 7.5, Lattic - 1, 0, 0.45, ML.panel, Tgranite());
    onWall(q, grove, t - 1.85, t + 1.85, Lattic - 1, Lattic - 0.3, 0, 0.45, ML.panel, Tgranite());
  }
  pnl(q, grove, entrance - 3, entrance + 3, 0, 12.5, 0.03, ML.glass);
  for (int k = 1; k < 4; k++) pnl(q, grove, entrance - 3, entrance + 3, k * 3.1, k * 3.1 + 0.12, 0.06, ML.mullion);
  for (const int s : {-1, 1}) onWall(q, grove, entrance + s * 3 - 0.4, entrance + s * 3 + 0.4, 0, 13.2, 0, 1.0, ML.light, Tgranite());
  onWall(q, grove, entrance - 3.4, entrance + 3.4, 12.5, 13.2, 0, 1.0, ML.light, Tgranite());
  onWall(q, grove, entrance - 4, entrance + 4, 4.2, 4.5, 0, 2.4, ML.band, Tmetal());
  for (const double dz : {-6.0, -8.4}) {
    const V3 p = P(grove, entrance + dz, 0, 1.4);
    blk(q, p[0] - 0.04, p[0] + 0.04, 6, 13, p[2] - 0.5, p[2] + 0.5, Rgb{0.25, 0.42, 0.55});
  }

  const double c = 9;
  const Ring tower{{xG - towerW, zBody}, {xG, zBody}, {xG, zH - c}, {xG - c, zH}, {xG - towerW, zH}};
  prismPoly(q, tower, 0, Ltower, ML.panel, Tgranite(), ML.roof);
  const double c2 = 3.5;
  const Ring low{{xG - c - 1, zH - c - 1}, {xG, zH - c - 1}, {xG, zH - c2}, {xG - c2, zH}, {xG - c - 1, zH}};
  prismPoly(q, low, 0, 11, ML.granite, Tgranite(), ML.roof);
  {
    const P2 a{xG, zH - c}, b{xG - c, zH};
    const double Lc = jsHypot({b.x - a.x, b.z - a.z});
    const double ux = (b.x - a.x) / Lc, uz = (b.z - a.z) / Lc;
    const double nx = uz, nz = -ux;
    auto at = [&](double t, double y, double o) -> V3 { return {a.x + ux * t + nx * o, y, a.z + uz * t + nz * o}; };
    auto face = [&](double t0, double t1, double y0, double y1, double o, const Rgb& col, double tag = 0) {
      quad(q, {at(t0, y0, o), at(t1, y0, o), at(t1, y1, o), at(t0, y1, o)}, V3{nx, 0, nz}, col, tag);
    };
    for (const double y : {13.5, 18.5, 23.5, 28.5}) {
      face(Lc / 2 - 1.9, Lc / 2 + 1.9, y, y + 3.3, 0.05, ML.frame, Tgranite());
      face(Lc / 2 - 1.6, Lc / 2 + 1.6, y + 0.2, y + 3.1, 0.08, ML.glass);
      face(Lc / 2 - 0.05, Lc / 2 + 0.05, y + 0.2, y + 3.1, 0.1, ML.mullion);
    }
    const double bands[5][3] = {{15.6, 0, 3.8}, {20.2, 9, Lc}, {25.0, 0, 4.2}, {29.8, 9.5, Lc}, {11.3, 0, Lc}};
    for (const auto& b3 : bands) face(b3[1], b3[2], b3[0], b3[0] + 1.1, 0.04, ML.band, Tmetal());
    const double sm[4][2] = {{2.2, 18.8}, {10.5, 23.4}, {2.2, 28.4}, {10.5, 14.2}};
    for (const auto& ty : sm) face(ty[0] - 0.6, ty[0] + 0.6, ty[1], ty[1] + 1.3, 0.05, ML.glass);
    face(Lc / 2 - 4.5, Lc / 2 + 4.5, 34.2, 35.8, 0.05, Rgb{0.25, 0.27, 0.3});
  }
  const Wall tg{'x', xG, 1}, th{'z', zH, 1};
  for (const double y : {15.6, 25.0}) {
    pnl(q, tg, zBody + 1, zH - c, y, y + 1.1, 0.04, ML.band, Tmetal());
    pnl(q, th, xG - towerW, xG - c, y, y + 1.1, 0.04, ML.band, Tmetal());
  }
  for (const double y : {12.6, 18.6, 22.0, 28.6, 33.4}) {
    pnl(q, tg, zBody + 6.5, zBody + 8.0, y, y + 1.6, 0.05, ML.glass);
    pnl(q, th, xG - towerW + 1.6, xG - towerW + 3.1, y, y + 1.6, 0.05, ML.glass);
  }
  pnl(q, tg, zBody + 2, zH - c - 1.5, 34.2, 35.8, 0.05, Rgb{0.25, 0.27, 0.3});
  railing(q, Ring(tower.begin(), tower.begin() + 4), Ltower, "glass", 1.1);

  const double PH = 15.5;
  blk(q, xF, xG - towerW, 0, PH, zH - pod, zH, ML.panel, Tgranite());
  blk(q, xF, xG - towerW, 0, PH, zBody, zH - pod, ML.panel, Tgranite());
  const Wall hw{'z', zH, 1};
  pnl(q, hw, xF, xG - towerW, 11.6, 12.6, 0.04, ML.band, Tmetal());
  {
    const double n = std::floor((xG - towerW - xF - 2) / 5);
    for (int i = 0; i < n; i++) {
      const double t = xF + 1 + (i + 0.5) * ((xG - towerW - xF - 2) / n);
      gridWindow(q, hw, t, 1.4, 3.2, 4.4, 0.03, 3, 2);
      pnl(q, hw, t - 0.6, t + 0.6, 9.0, 11.0, 0.05, ML.glass);
      if (i % 2 == 0) pnl(q, hw, t - 1.6, t + 1.6, 13.0, 14.6, 0.05, ML.glass);
    }
  }
  railing(q, {{xF + 0.3, zH - 0.3}, {xG - towerW - 0.3, zH - 0.3}}, PH, "posts", 1.1);
  for (const double t : {zH - pod + 3.5, zH - pod / 2, zH - 3.5}) {
    gridWindow(q, fulton, t, 1.4, 2.6, 4.4, 0.03, 2, 2);
    pnl(q, fulton, t - 0.6, t + 0.6, 9.0, 11.0, 0.05, ML.glass);
  }
  pnl(q, fulton, zH - pod, zH, 11.6, 12.6, 0.04, ML.band, Tmetal());
  {
    const double d0 = xF + 5, d1 = xG - towerW;
    const double chord = d1 - d0;
    const double sag = jsMin(8, pod * 0.55 + 1);
    const double R = (chord * chord) / (8 * sag) + sag / 2;
    const double cx = (d0 + d1) / 2;
    const double cz = zBody + sag - R;
    const double half = avatarkit::jsAsin(chord / 2 / R);
    const int segs = 14;
    const double top = 36;
    Ring pts;
    for (int i = 0; i <= segs; i++) {
      const double a = -half + (2 * half * i) / segs;
      pts.push_back({cx + jsSin(a) * R, cz + jsCos(a) * R});
    }
    for (int i = 0; i < segs; i++) {
      const P2 a = pts[i], b = pts[i + 1];
      const double am = -half + (2 * half * (i + 0.5)) / segs;
      quad(q, {V3{a.x, PH, a.z}, V3{b.x, PH, b.z}, V3{b.x, top, b.z}, V3{a.x, top, a.z}}, V3{jsSin(am), 0, jsCos(am)}, ML.drum, Tgranite());
    }
    Ring rv(pts.rbegin(), pts.rend());
    capPolygon(q, rv, top, ML.roof, Tconc());
    for (int i = 0; i < segs; i++) {
      const P2 a = pts[i], b = pts[i + 1];
      const double am = -half + (2 * half * (i + 0.5)) / segs;
      const double o = 0.5;
      quad(q, {V3{a.x + jsSin(am) * o, top - 0.6, a.z + jsCos(am) * o}, V3{b.x + jsSin(am) * o, top - 0.6, b.z + jsCos(am) * o},
               V3{b.x + jsSin(am) * o, top, b.z + jsCos(am) * o}, V3{a.x + jsSin(am) * o, top, a.z + jsCos(am) * o}}, V3{jsSin(am), 0, jsCos(am)}, ML.light, Tgranite());
    }
    const int cols = 9;
    for (int r = 0; r < 8; r++) {
      const double y = PH + 1.6 + r * 2.35;
      for (int k = 0; k < cols; k++) {
        const double f = (k + 0.5 + (r % 2 ? 0.5 : 0)) / (cols + 0.5);
        const double a = -half + 2 * half * f;
        const double sx = jsSin(a), czz = jsCos(a);
        const double px = cx + sx * (R + 0.04);
        const double pz = cz + czz * (R + 0.04);
        const double hw2 = 0.6;
        quad(q, {V3{px - czz * hw2, y, pz + sx * hw2}, V3{px + czz * hw2, y, pz - sx * hw2}, V3{px + czz * hw2, y + 1.3, pz - sx * hw2}, V3{px - czz * hw2, y + 1.3, pz + sx * hw2}}, V3{sx, 0, czz}, ML.glass);
      }
    }
  }
  for (const double y : {17.0, 21.5, 26.0, 30.5}) pnl(q, Wall{'z', zBody, 1}, xF + 1.2, xF + 3.6, y, y + 1.8, 0.05, ML.glass);

  {
    Ring sk{{xG - 33.1, zF + 21.7}, {xG - 14.9, zF + 33.8}, {xG - 22.9, zF + 46.1}, {xG - 41.1, zF + 34.0}};
    double area = 0;
    for (int i = 0; i < 4; i++) { const int j = (i + 1) % 4; area += sk[i].x * sk[j].z - sk[j].x * sk[i].z; }
    if (area < 0) std::reverse(sk.begin(), sk.end());
    prismPoly(q, sk, Lslab - 0.2, Lslab + 1.0, ML.light, Tgranite(), ML.sky);
    double sxm = 0, szm = 0;
    for (const P2& p : sk) sxm += p.x;
    for (const P2& p : sk) szm += p.z;
    const P2 m{sxm / 4, szm / 4};
    Ring inner;
    for (const P2& p : sk) inner.push_back({m.x + (p.x - m.x) * 0.45, m.z + (p.z - m.z) * 0.45});
    const double yb = Lslab + 1.0;
    const double yt = yb + 3.2;
    for (int i = 0; i < 4; i++) {
      const int j = (i + 1) % 4;
      const double ex = sk[j].x - sk[i].x, ez = sk[j].z - sk[i].z;
      const double el = jsOr1(jsHypot({ex, ez}));
      quad(q, {V3{sk[i].x, yb, sk[i].z}, V3{sk[j].x, yb, sk[j].z}, V3{inner[j].x, yt, inner[j].z}, V3{inner[i].x, yt, inner[i].z}},
           V3{(ez / el) * 0.7, 0.7, (-ex / el) * 0.7}, ML.sky, Tglass());
    }
    capPolygon(q, inner, yt, ML.sky, Tglass());
    for (int i = 0; i < 4; i++) {
      const P2 a = sk[i], b = inner[i];
      quad(q, {V3{a.x - 0.1, yb + 0.02, a.z}, V3{a.x + 0.1, yb + 0.02, a.z}, V3{b.x + 0.1, yt + 0.02, b.z}, V3{b.x - 0.1, yt + 0.02, b.z}}, V3{0, 1, 0}, Rgb{0.3, 0.32, 0.35}, Tmetal());
    }
  }
  blk(q, xc - 8, xc + 2, Lslab, Lslab + 3.2, zBody - 16, zBody - 6, Rgb{0.62, 0.63, 0.64}, Tmetal());
  blk(q, xF + 6, xF + 13, Lslab, Lslab + 2.4, zF + 60, zF + 70, Rgb{0.62, 0.63, 0.64}, Tmetal());
  placed(out, q, F.angle, 0, 0);
}

}  // namespace lib_ts

inline bool hasLib(const std::string& k) { return k == "asianArtMuseum" || k == "mainLibrary"; }
inline bool buildLib(const std::string& k, MeshBuilder& out, const Fit& fit) {
  if (k == "asianArtMuseum") { lib_ts::asianArtMuseum(out, fit); return true; }
  if (k == "mainLibrary") { lib_ts::mainLibrary(out, fit); return true; }
  return false;
}

}  // namespace lmt9
}  // namespace geo
