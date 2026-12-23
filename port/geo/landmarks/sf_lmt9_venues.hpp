// lmT9: sf/civic/venues.ts (sfConservatory, bowesCenter, sfjazzCenter, b4_ballet_256720199 = sfBallet, phillipBurtonFederal). Line-by-line; `// venues.ts:N` tags.
// The signText() calls fill MeshBuilder::signs.
#pragma once
#include "sf_lmt9_common.hpp"
#include "signage.hpp"

namespace geo {
namespace lmt9 {
namespace venues_ts {

using V3 = geo::V3;
inline double T_terracotta() { return surfaceTag("terracotta"); }
inline double T_granite() { return surfaceTag("granite"); }
inline double T_metal() { return surfaceTag("metal"); }
inline double T_concrete() { return surfaceTag("concrete"); }
inline double T_glass() { return surfaceTag("glass"); }
inline double T_stucco() { return surfaceTag("stucco"); }

// venues.ts:33
struct Edge { P2 a, b; double tx, tz, nx, nz, L, heading; };
inline Edge edgeOf(const Ring& ring, int i) {
  const int n = (int)ring.size();
  const P2 a = ring[((i % n) + n) % n];
  const P2 b = ring[(((i + 1) % n) + n) % n];
  const double L = jsOr1(jsHypot({b.x - a.x, b.z - a.z}));
  const double tx = (b.x - a.x) / L;
  const double tz = (b.z - a.z) / L;
  return Edge{a, b, tx, tz, tz, -tx, L, jsAtan2(tz, -tx)};
}
// :52
inline Ring wallsOf(const Fit& fit) {
  Ring r = (fit.ring && fit.ring->size() >= 3) ? geo::simplifyRing(*fit.ring, 1.5, 0.06)
                                                : Ring{{-fit.hx, -fit.hz}, {fit.hx, -fit.hz}, {fit.hx, fit.hz}, {-fit.hx, fit.hz}};
  double area = 0;
  for (size_t i = 0; i < r.size(); i++) { const P2 a = r[i]; const P2 b = r[(i + 1) % r.size()]; area += a.x * b.z - b.x * a.z; }
  if (area >= 0) return r;
  std::reverse(r.begin(), r.end());
  return r;
}
inline int longestIndex(const Ring& ring) {  // :60
  int best = 0;
  for (int i = 1; i < (int)ring.size(); i++) if (edgeOf(ring, i).L > edgeOf(ring, best).L) best = i;
  return best;
}
inline int frontIndex(const Ring& ring) {  // :67
  int best = 0;
  double score = INFINITY;
  for (int i = 0; i < (int)ring.size(); i++) {
    const Edge e = edgeOf(ring, i);
    const double s = e.nz - e.L * 0.002;
    if (s < score) { score = s; best = i; }
  }
  return best;
}
inline P2 at(const Edge& e, double u, double o) { return {e.a.x + e.tx * u + e.nx * o, e.a.z + e.tz * u + e.nz * o}; }  // :79
inline void quad(MeshBuilder& out, const std::array<V3, 4>& p, const V3& n, const Rgb& c, double tag) { out.quad(p, n, UVQ, c, tag); }  // :81

// :85
inline void slab(MeshBuilder& out, const Edge& e, double u0, double u1, double o0, double o1, double y0, double y1, const Rgb& c, double tag, bool bottom = false) {
  auto P = [&](double u, double o, double y) -> V3 { return {e.a.x + e.tx * u + e.nx * o, y, e.a.z + e.tz * u + e.nz * o}; };
  quad(out, {{P(u0, o1, y0), P(u1, o1, y0), P(u1, o1, y1), P(u0, o1, y1)}}, {e.nx, 0, e.nz}, c, tag);
  quad(out, {{P(u1, o0, y0), P(u0, o0, y0), P(u0, o0, y1), P(u1, o0, y1)}}, {-e.nx, 0, -e.nz}, c, tag);
  quad(out, {{P(u0, o0, y0), P(u0, o1, y0), P(u0, o1, y1), P(u0, o0, y1)}}, {-e.tx, 0, -e.tz}, c, tag);
  quad(out, {{P(u1, o1, y0), P(u1, o0, y0), P(u1, o0, y1), P(u1, o1, y1)}}, {e.tx, 0, e.tz}, c, tag);
  quad(out, {{P(u0, o0, y1), P(u0, o1, y1), P(u1, o1, y1), P(u1, o0, y1)}}, {0, 1, 0}, c, tag);
  if (bottom) quad(out, {{P(u0, o1, y0), P(u0, o0, y0), P(u1, o0, y0), P(u1, o1, y0)}}, {0, -1, 0}, c, tag);
}
// :96
inline void ledge(MeshBuilder& out, const Edge& e, double u0, double u1, double o, double y0, double y1, const Rgb& c, double tag, bool cheeks = true) {
  auto P = [&](double u, double oo, double y) -> V3 { return {e.a.x + e.tx * u + e.nx * oo, y, e.a.z + e.tz * u + e.nz * oo}; };
  quad(out, {{P(u0, o, y0), P(u1, o, y0), P(u1, o, y1), P(u0, o, y1)}}, {e.nx, 0, e.nz}, c, tag);
  quad(out, {{P(u0, 0, y1), P(u0, o, y1), P(u1, o, y1), P(u1, 0, y1)}}, {0, 1, 0}, c, tag);
  if (cheeks) {
    quad(out, {{P(u0, 0, y0), P(u0, o, y0), P(u0, o, y1), P(u0, 0, y1)}}, {-e.tx, 0, -e.tz}, c, tag);
    quad(out, {{P(u1, o, y0), P(u1, 0, y0), P(u1, 0, y1), P(u1, o, y1)}}, {e.tx, 0, e.tz}, c, tag);
  }
}
// :107
inline void panel(MeshBuilder& out, const Edge& e, double u0, double u1, double o, double y0, double y1, const Rgb& c, double tag) {
  auto P = [&](double u, double y) -> V3 { return {e.a.x + e.tx * u + e.nx * o, y, e.a.z + e.tz * u + e.nz * o}; };
  quad(out, {{P(u0, y0), P(u1, y0), P(u1, y1), P(u0, y1)}}, {e.nx, 0, e.nz}, c, tag);
}
// :113
inline void soffit(MeshBuilder& out, const Edge& e, double u0, double u1, double o0, double o1, double y, const Rgb& c, double tag) {
  auto P = [&](double u, double o) -> V3 { return {e.a.x + e.tx * u + e.nx * o, y, e.a.z + e.tz * u + e.nz * o}; };
  quad(out, {{P(u0, o1), P(u0, o0), P(u1, o0), P(u1, o1)}}, {0, -1, 0}, c, tag);
}
// :119
inline Ring strip(const Edge& e, double u0, double u1, double d) {
  Ring r{at(e, u0, -d), at(e, u1, -d), at(e, u1, 0), at(e, u0, 0)};
  std::reverse(r.begin(), r.end());
  return r;
}
// :122
inline Ring behind(const Ring& ring, const Edge& e, double d) {
  auto o = [&](const P2& p) { return (p.x - e.a.x) * e.nx + (p.z - e.a.z) * e.nz + d; };
  Ring res;
  for (size_t i = 0; i < ring.size(); i++) {
    const P2 p = ring[i];
    const P2 q = ring[(i + 1) % ring.size()];
    const double op = o(p);
    const double oq = o(q);
    if (op <= 0) res.push_back(p);
    if ((op < 0 && oq > 0) || (op > 0 && oq < 0)) {
      const double t = op / (op - oq);
      res.push_back({p.x + (q.x - p.x) * t, p.z + (q.z - p.z) * t});
    }
  }
  return res;
}
// :140
inline Ring between(const Ring& ring, const Edge& e, double u0, double u1) {
  auto clip = [](const Ring& r, const std::function<double(const P2&)>& f) {
    Ring res;
    for (size_t i = 0; i < r.size(); i++) {
      const P2 p = r[i];
      const P2 q = r[(i + 1) % r.size()];
      const double fp = f(p);
      const double fq = f(q);
      if (fp >= 0) res.push_back(p);
      if ((fp < 0 && fq > 0) || (fp > 0 && fq < 0)) {
        const double t = fp / (fp - fq);
        res.push_back({p.x + (q.x - p.x) * t, p.z + (q.z - p.z) * t});
      }
    }
    return res;
  };
  auto u = [&](const P2& p) { return (p.x - e.a.x) * e.tx + (p.z - e.a.z) * e.tz; };
  return clip(clip(ring, [&](const P2& p) { return u(p) - u0; }), [&](const P2& p) { return u1 - u(p); });
}
// :161
inline void mass(MeshBuilder& out, const Ring& ring, double y0, double y1, const TowerFace& f, const Rgb& roof, double roofTag, const std::vector<int>* edges = nullptr) {
  if (ring.size() < 3) return;
  faceBand(out, ring, y0, y1, f, edges);
  capPolygon(out, ring, y1, roof, roofTag);
}

inline const Rgb CREAM{0.86, 0.83, 0.74}, CREAM_SHADE{0.74, 0.71, 0.62}, GILT{0.86, 0.74, 0.47}, VERDIGRIS{0.36, 0.5, 0.44}, PLINTH{0.6, 0.6, 0.58};
inline const Rgb BEIGE{0.79, 0.75, 0.67}, MULLION{0.36, 0.37, 0.39}, WINDOW{0.16, 0.19, 0.22};

// :224
inline void oakFront(MeshBuilder& out, const Edge& e, double u0, double u1, double eaves) {
  const double W = u1 - u0;
  const double mid = (u0 + u1) / 2;
  const double pier = W * 0.11;
  const double base = 9.0;
  const double colTop = 21.4;
  const double Tt = T_terracotta(), Tg = T_granite(), Tgl = T_glass();
  slab(out, e, u0, u1, -0.3, 0.35, 0, 1.3, PLINTH, Tg);
  slab(out, e, u0, u1, -0.3, 0.18, 1.3, base, CREAM, Tt);
  for (const double y : {3.0, 5.4, 7.6}) ledge(out, e, u0, u1, 0.24, y, y + 0.32, CREAM_SHADE, Tt, false);
  const double bay = (W - 2 * pier) / 5;
  for (int k = 0; k < 5; k++) {
    const double c = u0 + pier + bay * (k + 0.5);
    if (k == 2) continue;
    panel(out, e, c - bay * 0.3, c + bay * 0.3, 0.2, 1.6, 4.4, WINDOW, Tgl);
    panel(out, e, c - bay * 0.3, c + bay * 0.3, 0.2, 5.9, 8.5, WINDOW, Tgl);
  }
  for (const double c : {u0 + pier / 2, u1 - pier / 2}) {
    panel(out, e, c - pier * 0.28, c + pier * 0.28, 0.2, 1.6, 4.4, WINDOW, Tgl);
    panel(out, e, c - pier * 0.28, c + pier * 0.28, 0.2, 5.9, 8.5, WINDOW, Tgl);
  }
  panel(out, e, mid - 1.3, mid + 1.3, 0.19, 0, 4.6, Rgb{0.12, 0.13, 0.14}, Tgl);
  slab(out, e, mid - 2.0, mid - 1.3, 0, 0.5, 0, 5.4, CREAM, Tt);
  slab(out, e, mid + 1.3, mid + 2.0, 0, 0.5, 0, 5.4, CREAM, Tt);
  slab(out, e, mid - 2.3, mid + 2.3, 0, 0.7, 5.4, 6.0, CREAM, Tt);
  {
    auto P = [&](double u, double o, double y) -> V3 { return {e.a.x + e.tx * u + e.nx * o, y, e.a.z + e.tz * u + e.nz * o}; };
    const double yb = 6.0;
    const double h = 1.3;
    quad(out, {{P(mid - 2.4, 0.7, yb), P(mid + 2.4, 0.7, yb), P(mid, 0.7, yb + h), P(mid, 0.7, yb + h)}}, {e.nx, 0, e.nz}, CREAM, Tt);
    const V3 up{e.nx * 0.5, 0.86, e.nz * 0.5};
    quad(out, {{P(mid - 2.4, 0.7, yb), P(mid - 2.4, 0, yb), P(mid, 0, yb + h), P(mid, 0.7, yb + h)}}, up, CREAM, Tt);
    quad(out, {{P(mid, 0.7, yb + h), P(mid, 0, yb + h), P(mid + 2.4, 0, yb), P(mid + 2.4, 0.7, yb)}}, up, CREAM, Tt);
    quad(out, {{P(mid - 1.6, 0.72, yb + 0.15), P(mid + 1.6, 0.72, yb + 0.15), P(mid, 0.72, yb + h * 0.7), P(mid, 0.72, yb + h * 0.7)}}, {e.nx, 0, e.nz}, CREAM_SHADE, Tt);
  }
  slab(out, e, mid - 2.6, mid + 2.6, 0.35, 1.25, 0, 0.16, PLINTH, Tg);
  ledge(out, e, u0, u1, 0.3, base - 0.9, base - 0.45, VERDIGRIS, Tt, false);
  ledge(out, e, u0, u1, 0.36, base - 0.45, base, GILT, Tt, false);
  slab(out, e, u0 - 0.2, u1 + 0.2, -0.3, 0.8, base, base + 0.55, CREAM, Tt);
  slab(out, e, u0, u0 + pier, -0.3, 0.35, base + 0.55, eaves - 2.4, CREAM, Tt);
  slab(out, e, u1 - pier, u1, -0.3, 0.35, base + 0.55, eaves - 2.4, CREAM, Tt);
  panel(out, e, u0 + pier, u1 - pier, -0.25, base + 0.55, eaves - 2.4, CREAM_SHADE, Tt);
  for (const double c : {u0 + pier / 2, u1 - pier / 2}) ledge(out, e, c - pier * 0.3, c + pier * 0.3, 0.45, base + 1.2, colTop - 0.6, CREAM, Tt);
  const int cols = 4;
  const double span = (u1 - pier) - (u0 + pier);
  const double pitch = span / (cols + 1);
  for (int k = 0; k < 5; k++) {
    const double c = u0 + pier + pitch * (k + 0.5);
    const double w = pitch * 0.62;
    for (const auto& yy : {std::pair<double, double>{base + 1.6, base + 4.4}, std::pair<double, double>{base + 5.4, base + 8.2}, std::pair<double, double>{base + 9.0, base + 10.4}}) {
      const double ya = yy.first, yb = yy.second;
      panel(out, e, c - w / 2, c + w / 2, -0.22, ya, yb, WINDOW, Tgl);
      ledge(out, e, c - w / 2 - 0.15, c + w / 2 + 0.15, 0.06, ya - 0.55, ya - 0.05, GILT, Tt, false);
      ledge(out, e, c - 0.1, c + 0.1, 0.03, ya, yb, CREAM, Tt, false);
    }
    slab(out, e, c - w / 2 - 0.2, c + w / 2 + 0.2, 0, 0.65, base + 0.55, base + 1.5, Rgb{0.9, 0.88, 0.82}, Tt);
  }
  for (int k = 1; k <= cols; k++) {
    const P2 p = at(e, u0 + pier + pitch * k, 1.05);
    ColumnOpts co; co.order = ColumnOrder::ionic; co.tier = ColumnTier::near; co.tag = Tt; co.heading = e.heading; co.flutes = true; co.trim = CREAM;
    classicalColumn(out, p.x, p.z, base + 0.55, colTop, 0.62, GILT, co);
  }
  slab(out, e, u0, u1, -0.3, 1.7, colTop, colTop + 0.9, CREAM, Tt, true);
  slab(out, e, u0, u1, -0.3, 0.45, colTop + 0.9, eaves - 1.0, CREAM, Tt);
  ledge(out, e, u0, u1, 0.5, eaves - 1.6, eaves - 1.3, GILT, Tt, false);
  slab(out, e, u0 - 0.3, u1 + 0.3, -0.3, 1.25, eaves - 1.0, eaves - 0.25, CREAM, Tt, true);
  slab(out, e, u0 - 0.3, u1 + 0.3, -0.3, 1.15, eaves - 0.25, eaves, CREAM, Tt);
  const double nAnt = jsRound(W / 1.25);
  for (int k = 0; k <= nAnt; k++) {
    const P2 p = at(e, u0 + (W * k) / nAnt, 1.0);
    box(out, p.x, eaves + 0.25, p.z, 0.16, 0.25, 0.16, CREAM, Tt);
  }
}

// :179
inline void sfConservatory(MeshBuilder& out, const Fit& fit) {
  const Ring ring = wallsOf(fit);
  const Edge front = edgeOf(ring, longestIndex(ring));
  const double L = front.L;
  const double hist = jsMin(24, L * 0.55);
  const double uH = L - hist;
  const double D = 18;
  const double back = 29;
  const double eaves = 25.6;
  const Ring rear = behind(ring, front, D);
  const TowerFace plain = tface(FaceKind::blank, BEIGE, "stucco");
  const TowerFace upper = pface(BEIGE, WINDOW, 5.5, 3.8, 0.74, "stucco");
  faceBand(out, rear, 0, 11, plain);
  mass(out, rear, 11, back, upper, BEIGE, T_stucco());
  const Ring westRing = strip(front, 0, uH, D);
  const std::vector<int> e123{1, 2, 3};
  faceBand(out, westRing, 0, 11, plain, &e123);
  faceBand(out, westRing, 11, back, upper, &e123);
  capPolygon(out, westRing, back, BEIGE, T_stucco());
  {
    const Edge e = edgeOf(westRing, 0);
    slab(out, e, 0, e.L, -0.2, 0.15, 0, 4.2, MULLION, T_granite());
    panel(out, e, 0.3, e.L - 0.3, 0.02, 4.2, back - 1.2, Rgb{0.27, 0.32, 0.37}, T_glass());
    const double n = jsMax(2, jsRound(e.L / 1.6));
    for (int k = 0; k <= n; k++) {
      const double u = 0.3 + ((e.L - 0.6) * k) / n;
      ledge(out, e, u - 0.07, u + 0.07, 0.18, 4.2, back - 1.2, MULLION, T_metal(), false);
    }
    for (double y = 4.2; y < back - 1.5; y += 3.6) ledge(out, e, 0.3, e.L - 0.3, 0.22, y, y + 0.3, MULLION, T_metal(), false);
    slab(out, e, 0, 0.6, -0.2, 0.3, 4.2, back, MULLION, T_metal());
    slab(out, e, e.L - 0.6, e.L, -0.2, 0.3, 4.2, back, MULLION, T_metal());
    slab(out, e, 0, e.L, -0.2, 0.3, back - 1.2, back + 0.4, BEIGE, T_stucco());
  }
  const Ring histRing = strip(front, uH, L, D);
  faceBand(out, histRing, 0, eaves, tface(FaceKind::blank, CREAM_SHADE, "terracotta"), &e123);
  capPolygon(out, histRing, eaves - 0.2, Rgb{0.55, 0.55, 0.55}, T_concrete());
  oakFront(out, front, uH, L, eaves);
}

inline const Rgb WHITE_PANEL{0.9, 0.9, 0.88}, BOWES_GLASS{0.24, 0.3, 0.37}, BANNER{0.6, 0.1, 0.13};

// :316
inline void bowesCenter(MeshBuilder& out, const Fit& fit) {
  const Ring ring = wallsOf(fit);
  const int fi = frontIndex(ring);
  const double H = jsMax(40, fit.height ? fit.height : 46);
  const double g = 7;
  const double band = H - 9.6;
  const Ring inner = insetRing(ring, 0.8);
  faceBand(out, inner, 0, g, cface(Rgb{0.32, 0.33, 0.35}, Rgb{0.2, 0.24, 0.28}, 2.4, g / 2, ""));
  for (int i = 0; i < (int)ring.size(); i++) {
    const Edge e = edgeOf(ring, i);
    soffit(out, e, 0, e.L, -0.8, 0, g, Rgb{0.82, 0.82, 0.8}, T_concrete());
    slab(out, e, 0, 0.8, -0.8, 0, 0, g, Rgb{0.82, 0.82, 0.8}, T_concrete());
  }
  faceBand(out, ring, g, band, pface(WHITE_PANEL, BOWES_GLASS, 2.9, (band - g) / 9, 0.6, "concrete"));
  for (int i = 0; i < (int)ring.size(); i++) {
    const Edge e = edgeOf(ring, i);
    ledge(out, e, 0, e.L, 0.35, band - 0.2, band + 0.6, WHITE_PANEL, T_concrete());
    ledge(out, e, 0, e.L, 0.12, g - 0.2, g + 0.5, WHITE_PANEL, T_concrete());
  }
  const Ring top = insetRing(ring, 0.5);
  faceBand(out, top, band + 0.6, H - 0.6, cface(Rgb{0.7, 0.72, 0.74}, BOWES_GLASS, 1.8, 4.3, ""));
  capPolygon(out, ring, H, Rgb{0.62, 0.63, 0.63}, T_concrete());
  const Edge front = edgeOf(ring, fi);
  const double louvreY0 = band + 4.6;
  for (int i = 0; i < (int)ring.size(); i++) {
    const Edge e = edgeOf(ring, i);
    const bool openAtEnd = i == fi;
    const bool openAtStart = i == (fi + 1) % (int)ring.size();
    const double s0 = openAtStart ? 9 : 0;
    const double s1 = openAtEnd ? e.L - 9 : e.L;
    const double n = jsMax(1, jsRound((s1 - s0) / 1.1));
    for (int k = 0; k <= n; k++) {
      const double u = s0 + ((s1 - s0) * k) / n;
      slab(out, e, u - 0.09, u + 0.09, -0.3, 0.45, louvreY0, H + 0.4, WHITE_PANEL, T_metal());
    }
    slab(out, e, s0, s1, -0.3, 0.45, H + 0.4, H + 0.8, WHITE_PANEL, T_concrete());
  }
  const double bw = jsMin(15, front.L * 0.42);
  const double bu = front.L - 3 - bw / 2;
  slab(out, front, bu - bw / 2, bu + bw / 2, 0, 0.25, g - 2.4, g - 0.3, BANNER, T_metal());
  // :364-367 the Conservatory's name on the banner
  const P2 c = at(front, bu + 1.5, 0.28);
  signText(out, "SAN FRANCISCO", c.x, g - 1.0, c.z, 0.55, {0.95, 0.82, 0.4}, front.heading);
  signText(out, "CONSERVATORY OF MUSIC", c.x, g - 1.75, c.z, 0.55, {0.95, 0.82, 0.4}, front.heading);
  slab(out, front, bu - bw / 2 + 0.6, bu - bw / 2 + 1.8, 0.25, 0.3, g - 1.95, g - 0.75, Rgb{0.9, 0.7, 0.2}, T_metal());
}

inline const Rgb PRECAST{0.74, 0.76, 0.77}, JAZZ_GLASS{0.2, 0.25, 0.3}, LOBBY{0.3, 0.31, 0.31};

// :378
inline void sfjazzCenter(MeshBuilder& out, const Fit& fit) {
  const Ring ring = wallsOf(fit);
  const int fi = frontIndex(ring);
  const double H = jsMax(12, fit.height ? fit.height : 13);
  const double g = 5.0;
  const double rec = 1.6;
  const std::vector<int> streets{fi, (fi + 1) % (int)ring.size()};
  std::vector<int> others;
  for (int i = 0; i < (int)ring.size(); i++) if (std::find(streets.begin(), streets.end(), i) == streets.end()) others.push_back(i);
  faceBand(out, ring, 0, H + 0.6, pface(PRECAST, JAZZ_GLASS, 7, 4.3, 0.75, "concrete"), &others);
  capPolygon(out, ring, H + 0.6, Rgb{0.55, 0.56, 0.57}, T_concrete());
  const Edge fr = edgeOf(ring, fi);
  const Ring hall = behind(between(ring, fr, fr.L * 0.18, fr.L * 0.72), fr, 12);
  mass(out, insetRing(hall, 2.5), H + 0.6, H + 4.4, tface(FaceKind::blank, Rgb{0.46, 0.47, 0.49}, "concrete"), Rgb{0.4, 0.41, 0.42}, T_concrete());
  for (const int i : streets) {
    const Edge e = edgeOf(ring, i);
    const bool cornerAtEnd = i == fi;
    auto glassy = [&](double u) { return cornerAtEnd ? u > e.L - 9 : u < 9; };
    panel(out, e, 0, e.L, -rec, 0, g, LOBBY, T_glass());
    for (double u = 0; u <= e.L; u += 3) ledge(out, e, u - 0.04, u + 0.04, 0.06 - rec, 0, g, Rgb{0.3, 0.31, 0.33}, T_metal(), false);
    soffit(out, e, 0, e.L, -rec, 0, g, Rgb{0.72, 0.73, 0.73}, T_concrete());
    const double nCol = jsMax(2, jsRound(e.L / 9));
    for (int k = 1; k < nCol; k++) {
      const P2 p = at(e, (e.L * k) / nCol, -0.5);
      prism(out, p.x, p.z, 0, g, 0.18, 8, Rgb{0.55, 0.56, 0.58}, T_metal());
    }
    panel(out, e, 0, e.L, 0, g, H, JAZZ_GLASS, T_glass());
    const double pitch = 3.6;
    const double n = jsMax(2, jsRound(e.L / pitch));
    const double bw = e.L / n;
    for (int k = 0; k < n; k++) {
      struct Row { double y0, y1, shift; };
      for (const Row& r : {Row{g + 0.9, g + 4.0, 0.3}, Row{g + 4.6, H - 0.6, 0.7}}) {
        const double u = bw * (k + r.shift);
        if (glassy(u)) continue;
        slab(out, e, u - bw * 0.16, u + bw * 0.16, 0, 0.4, r.y0, r.y1, PRECAST, T_concrete());
      }
    }
    struct Row3 { double y0, y1, o; };
    for (const Row3& r : {Row3{g, g + 0.9, 0.45}, Row3{g + 4.0, g + 4.6, 0.3}, Row3{H - 0.6, H + 0.6, 0.5}}) {
      slab(out, e, 0, e.L, -0.2, r.o, r.y0, r.y1, PRECAST, T_concrete(), r.y0 == g);
    }
    const double c0 = cornerAtEnd ? e.L - 9 : 0;
    const double c1 = cornerAtEnd ? e.L : 9;
    panel(out, e, c0, c1, 0.02, g + 0.9, H - 0.6, Rgb{0.36, 0.42, 0.47}, T_glass());
    for (double u = c0; u <= c1 + 0.01; u += 1.5) ledge(out, e, u - 0.05, u + 0.05, 0.08, g + 0.9, H - 0.6, Rgb{0.62, 0.63, 0.64}, T_metal(), false);
    for (const double y : {g + 1.9, g + 5.6}) ledge(out, e, c0, c1, 0.1, y, y + 0.08, Rgb{0.25, 0.26, 0.28}, T_metal(), false);
  }
  const P2 p = at(fr, fr.L - 1.2, 0.9);
  box(out, p.x, (g + H) / 2 + 0.6, p.z, 0.45, (H - g) / 2 - 0.4, 0.45, Rgb{0.12, 0.15, 0.32}, T_metal());
  // :436-440 'SFJAZZ' on both faces of the blade
  for (const int s : {-1, 1}) {
    const P2 q{p.x + fr.tx * 0.47 * s, p.z + fr.tz * 0.47 * s};
    SignTextOpts o; o.heading = fr.heading - (s * M_PI) / 2; o.vertical = true;
    signText(out, "SFJAZZ", q.x, (g + H) / 2 + 0.6, q.z, 0.75, {0.95, 0.95, 0.95}, o);
  }
}

inline const Rgb BALLET{0.75, 0.75, 0.73}, BALLET_SHADE{0.5, 0.5, 0.49}, BALLET_GLASS{0.2, 0.23, 0.27};

// :449
inline void sfBallet(MeshBuilder& out, const Fit& fit) {
  const Ring ring = wallsOf(fit);
  const int fi = longestIndex(ring);
  const double H = jsMax(18, fit.height ? fit.height : 22);
  const Edge front = edgeOf(ring, fi);
  const Edge side = edgeOf(ring, fi + 1);
  const double loggia = H - 5.6;
  std::vector<int> others;
  for (int i = 0; i < (int)ring.size(); i++) if (i != fi && i != (fi + 1) % (int)ring.size()) others.push_back(i);
  faceBand(out, ring, 0, H, pface(BALLET, BALLET_GLASS, 4.2, 4.4, 0.55, "concrete"), &others);
  capPolygon(out, ring, H, Rgb{0.6, 0.6, 0.58}, T_concrete());
  for (int ei = 0; ei < 2; ei++) {
    const Edge& e = ei == 0 ? front : side;
    const bool isFront = ei == 0;
    const double e0 = isFront ? 0 : 7;
    const double e1 = isFront ? e.L - 11 : e.L;
    slab(out, e, 0, e.L, -0.3, 0.05, 0, loggia, BALLET, T_concrete());
    const double nb = jsMax(1, jsRound((e1 - e0) / 4.8));
    const double bw = (e1 - e0) / nb;
    for (int k = 0; k < nb; k++) {
      const double c = e0 + bw * (k + 0.5);
      panel(out, e, c - bw * 0.32, c + bw * 0.32, 0.07, 1.0, 3.6, BALLET_GLASS, T_glass());
      panel(out, e, c - bw * 0.32, c + bw * 0.32, 0.07, 4.6, 7.0, BALLET_GLASS, T_glass());
      for (const double y : {8.8, 12.2}) {
        if (y + 2.4 > loggia - 0.6) continue;
        panel(out, e, c - bw * 0.3, c - bw * 0.04, 0.07, y, y + 2.3, BALLET_GLASS, T_glass());
        panel(out, e, c + bw * 0.04, c + bw * 0.3, 0.07, y, y + 2.3, BALLET_GLASS, T_glass());
      }
      ledge(out, e, e0 + bw * k - 0.06, e0 + bw * k + 0.06, 0.03, 0, loggia, BALLET_SHADE, T_concrete(), false);
    }
    ledge(out, e, 0, e.L, 0.35, 7.6, 8.2, BALLET, T_concrete());
    panel(out, e, 0, e.L, -2.2, loggia, H - 1.6, BALLET_SHADE, T_concrete());
    for (int k = 0; k < jsMax(1, jsRound(e.L / 6)); k++) {
      const double c = (e.L * (k + 0.5)) / jsMax(1, jsRound(e.L / 6));
      panel(out, e, c - 1.4, c + 1.4, -2.15, loggia + 0.8, H - 2.4, BALLET_GLASS, T_glass());
    }
    soffit(out, e, 0, e.L, -2.2, 0, H - 1.6, BALLET_SHADE, T_concrete());
    {
      Ring cr{at(e, 0, -2.2), at(e, e.L, -2.2), at(e, e.L, 0), at(e, 0, 0)};
      std::reverse(cr.begin(), cr.end());
      capPolygon(out, cr, loggia, BALLET, T_concrete());
    }
    const double nc = jsMax(2, jsRound(e.L / 7.5));
    for (int k = 0; k <= nc; k++) {
      const P2 p = at(e, (e.L * k) / nc, -0.55);
      prism(out, p.x, p.z, loggia, H - 1.6, 0.5, 10, BALLET, T_concrete());
    }
    slab(out, e, 0, e.L, -2.2, 0.15, H - 1.6, H + 0.4, BALLET, T_concrete(), true);
  }
  // :499-500 the name on the Franklin parapet
  const P2 nm = at(front, front.L - 16, 0.18);
  signText(out, "SAN FRANCISCO BALLET", nm.x, H - 0.6, nm.z, 0.95, {0.14, 0.15, 0.17}, front.heading);
  const double u0 = front.L - 11;
  slab(out, front, u0, front.L, -1.2, 0.05, 0, 10.4, Rgb{0.66, 0.66, 0.64}, T_concrete());
  for (int k = 0; k < 10; k++) {
    const double ua = u0 + 1.2 + k * 0.92;
    panel(out, front, ua, ua + 0.92, 0.08 + (k % 2) * 0.35, 0, 9.0, k % 2 ? Rgb{0.3, 0.36, 0.42} : Rgb{0.22, 0.27, 0.32}, T_glass());
  }
  slab(out, side, 0, 7, -1.2, 0.05, 0, 9.0, Rgb{0.66, 0.66, 0.64}, T_concrete());
  for (int k = 0; k < 6; k++) {
    const double ua = 1.2 + k * 0.95;
    panel(out, side, ua, ua + 0.95, 0.08 + (k % 2) * 0.35, 0, 9.0, k % 2 ? Rgb{0.3, 0.36, 0.42} : Rgb{0.22, 0.27, 0.32}, T_glass());
  }
  slab(out, front, u0, u0 + 1.2, 0, 0.7, 0, 10.6, BALLET, T_concrete());
  slab(out, side, 0, 1.2, 0, 0.7, 0, 10.6, BALLET, T_concrete());
  slab(out, front, u0, front.L + 0.7, 0, 0.7, 9.0, 10.6, BALLET, T_concrete(), true);
  slab(out, side, -0.7, 7, 0, 0.7, 9.0, 10.6, BALLET, T_concrete(), true);
  for (int k = 0; k < 4; k++) {
    const double w = 4.6 - k * 1.1;
    const double c = u0 + 5.6;
    slab(out, front, c - w, c + w, 0, 0.6, 8.2 + k * 0.2 - 0.2, 9.0, BALLET, T_concrete(), true);
  }
  for (const double y : {4.4}) {
    for (int k = 0; k < 2; k++) {
      const double c = u0 + 3 + k * 5;
      prism(out, at(front, c, 0.5).x, at(front, c, 0.5).z, y, y + 1.0, 1.15, 8, BALLET, T_concrete());
    }
  }
}

inline const Rgb PIER{0.8, 0.79, 0.75}, BURTON_GLASS{0.29, 0.32, 0.36}, LOUVRE{0.26, 0.27, 0.28}, PLAZA{0.66, 0.65, 0.62};

// :540
inline void phillipBurtonFederal(MeshBuilder& out, const Fit& fit) {
  const Ring ring = wallsOf(fit);
  const double H = jsMax(60, fit.height ? fit.height : 95);
  const double base = 8;
  const double mech = H - 7.5;
  TowerFace shaft; shaft.kind = FaceKind::fins; shaft.wall = PIER; shaft.glass = BURTON_GLASS; shaft.pitch = 6.1; shaft.solid = 0.16; shaft.depth = 0.95; shaft.floor = 4.0; shaft.material = "concrete";
  faceBand(out, ring, base, mech, shaft);
  { TowerFace f = shaft; f.glass = LOUVRE; f.floor = H - mech; faceBand(out, ring, mech, H, f); }
  { TowerFace f = shaft; f.glass = Rgb{0.7, 0.69, 0.66}; f.floor = base; f.material = "ashlar"; faceBand(out, ring, 0, base, f); }
  capPolygon(out, ring, H, Rgb{0.58, 0.58, 0.57}, T_concrete());
  for (int i = 0; i < (int)ring.size(); i++) {
    const Edge e = edgeOf(ring, i);
    if (e.L < 8) continue;
    slab(out, e, 0, e.L, -0.2, 1.0, H, H + 0.6, PIER, T_concrete());
    const double n = jsMax(1, jsRound(e.L / 6.1));
    const double bw = e.L / n;
    for (int k = 0; k < n; k++) {
      const double u = bw * (k + 1.0 / 2);
      ledge(out, e, u - 0.06, u + 0.06, 0.12, base, mech, Rgb{0.62, 0.63, 0.63}, T_metal(), false);
    }
    for (const double y : {mech + 2, mech + 4, mech + 6}) ledge(out, e, 0, e.L, 0.1, y, y + 0.25, Rgb{0.4, 0.41, 0.42}, T_metal(), false);
  }
  const Ring plant = insetRing(ring, 12);
  mass(out, plant, H, H + 3.5, tface(FaceKind::blank, Rgb{0.62, 0.62, 0.6}, ""), Rgb{0.55, 0.55, 0.55}, T_concrete());
  const Edge fr = edgeOf(ring, frontIndex(ring));
  const double m = fr.L / 2;
  panel(out, fr, m - 9, m + 9, 0.05, 0.9, 5.2, Rgb{0.16, 0.18, 0.2}, T_glass());
  const double plazaD = 5.5;
  slab(out, fr, fr.L * 0.12, fr.L * 0.88, 0, plazaD, 0, 0.9, PLAZA, T_granite());
  for (int s = 0; s < 4; s++) slab(out, fr, m - 12, m + 12, plazaD, plazaD + 0.36 * (4 - s), 0, 0.9 - s * 0.225, PLAZA, T_granite());
  for (const double u : {fr.L * 0.18, fr.L * 0.3, fr.L * 0.7, fr.L * 0.82}) {
    slab(out, fr, u - 4, u + 4, 1.5, 4.5, 0.9, 1.5, PLAZA, T_granite());
    slab(out, fr, u - 3.8, u + 3.8, 1.7, 4.3, 1.5, 2.2, Rgb{0.3, 0.42, 0.26}, surfaceTag("foliage"));
  }
}

}  // namespace venues_ts

inline bool hasVenues9(const std::string& k) { return k == "sfConservatory" || k == "bowesCenter" || k == "sfjazzCenter" || k == "b4_ballet_256720199" || k == "phillipBurtonFederal"; }
inline bool buildVenues9(const std::string& k, MeshBuilder& out, const Fit& fit) {
  if (k == "sfConservatory") { venues_ts::sfConservatory(out, fit); return true; }
  if (k == "bowesCenter") { venues_ts::bowesCenter(out, fit); return true; }
  if (k == "sfjazzCenter") { venues_ts::sfjazzCenter(out, fit); return true; }
  if (k == "b4_ballet_256720199") { venues_ts::sfBallet(out, fit); return true; }
  if (k == "phillipBurtonFederal") { venues_ts::phillipBurtonFederal(out, fit); return true; }
  return false;
}

}  // namespace lmt9
}  // namespace geo
