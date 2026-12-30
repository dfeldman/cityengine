// landmarks/paris/palaces/hotel-monnaie.ts — the Hotel de la Monnaie on the Quai de Conti (Antoine, 1768-75): a rusticated
// arcaded ground storey, two storeys of tall windows, a strong cornice and balustrade; the projecting avant-corps with six
// giant Ionic columns. Line-by-line; `// hotel-monnaie.ts:N`.
#pragma once
#include <algorithm>
#include <cmath>
#include <vector>
#include "kit.hpp"
#include "fit.hpp"
#include "models.hpp"
#include "parts.hpp"
#include "paris_palaces_common.hpp"
#include "paris_palaces_wall.hpp"
#include "../js_trig.hpp"
#include "../jsnum.hpp"

namespace geo {
namespace hotel_monnaie_ts {

// hotel-monnaie.ts:11-15 tunables (metres)
constexpr double EAVES = 20;
constexpr double BASE = 6.8;
constexpr double BAY = 4.6;
constexpr int COLS = 6;
constexpr double COL_SP = 4.1;

// hotel-monnaie.ts:17 the signed area of a ring (a P2 list)
inline double area(const Ring& r) {
  double s = 0;
  for (size_t i = 0; i < r.size(); i++) {
    const P2 p = r[i];
    const P2 q = r[(i + 1) % r.size()];
    s = s + (p.x * q.z - q.x * p.z);
  }
  return s / 2;
}

// hotel-monnaie.ts:19-21 a Storey literal ({ y, h })
inline palaces::Storey storey(double y, double h) {
  palaces::Storey s;
  s.y = y;
  s.h = h;
  return s;
}

// hotel-monnaie.ts:62 a stretch of the front: rusticated arcaded base, tall windows, a shorter row over, cornice and balustrade
inline void front(const palaces::Wall& w, const palaces::Pal& p, const Rgb& iron) {
  // hotel-monnaie.ts:63
  const double d = 0.25;
  // hotel-monnaie.ts:64
  w.slab(0, w.L, 0, EAVES, d, p.stone, 0.05);
  // hotel-monnaie.ts:65
  for (double y = 0.6; y < BASE; y += 0.6) w.rect(0, w.L, y - 0.04, y + 0.04, p.deep, d + 0.03);
  // hotel-monnaie.ts:66
  w.slab(-0.05, w.L + 0.05, BASE, BASE + 0.4, d + 0.3, p.trim, 0);
  // hotel-monnaie.ts:67
  const double n = std::max(1.0, std::floor(w.L / BAY + 0.5));
  // hotel-monnaie.ts:68
  const double step = w.L / n;
  // hotel-monnaie.ts:69
  for (int i = 0; i < (int)n; i++) {
    // hotel-monnaie.ts:70
    const double m = step * ((double)i + 0.5);
    // hotel-monnaie.ts:71
    const double hw = std::min(1.05, step * 0.23);
    // hotel-monnaie.ts:72 ground floor: an arched opening in a rusticated pier
    w.arch(m, 0, hw * 1.9, BASE - 1.1, shade(p.stone, 0.8), d + 0.04);
    // hotel-monnaie.ts:73
    w.arch(m, 0, hw * 1.5, BASE - 1.5, p.glass, d + 0.07);
    // hotel-monnaie.ts:74 first floor: a tall window with balcony, a pediment on every other one
    w.rect(m - hw - 0.2, m + hw + 0.2, 8.1, 13.9, p.trim, d + 0.03);
    // hotel-monnaie.ts:75
    w.rect(m - hw, m + hw, 8.3, 13.7, p.glass, d + 0.06);
    // hotel-monnaie.ts:76
    w.rect(m - hw - 0.1, m + hw + 0.1, 8.3, 9.2, iron, d + 0.25);
    // hotel-monnaie.ts:77
    w.slab(m - hw - 0.35, m + hw + 0.35, 13.9, 14.15, d + 0.2, p.trim, 0);
    // hotel-monnaie.ts:78
    if (i % 2 == 0) w.ped(m - hw - 0.4, m + hw + 0.4, 14.15, 0.8, d + 0.18, p.trim);
    // hotel-monnaie.ts:79 second floor: shorter, plain
    w.rect(m - hw + 0.1, m + hw - 0.1, 15.3, 18.4, p.trim, d + 0.03);
    // hotel-monnaie.ts:80
    w.rect(m - hw + 0.3, m + hw - 0.3, 15.45, 18.25, p.glass, d + 0.06);
  }
  // hotel-monnaie.ts:82
  w.slab(0, w.L, 14.5, 14.75, d + 0.12, p.trim, 0);
  // hotel-monnaie.ts:83
  w.slab(-0.1, w.L + 0.1, EAVES - 1.3, EAVES - 0.8, d + 0.4, shade(p.trim, 0.96), 0);
  // hotel-monnaie.ts:84
  w.slab(-0.2, w.L + 0.2, EAVES - 0.8, EAVES, d + 0.85, p.trim, 0);
  // hotel-monnaie.ts:85 the balustrade: a rail, a base, and posts
  w.slab(-0.1, w.L + 0.1, EAVES, EAVES + 0.25, d + 0.6, p.trim, 0);
  // hotel-monnaie.ts:86
  w.slab(-0.1, w.L + 0.1, EAVES + 1.05, EAVES + 1.25, d + 0.6, p.trim, 0);
  // hotel-monnaie.ts:87
  const double k = std::floor(w.L / 1.6);
  // hotel-monnaie.ts:88
  for (int i = 0; i <= (int)k; i++) {
    // hotel-monnaie.ts:89
    const double u = ((double)i * w.L) / k;
    // hotel-monnaie.ts:89
    w.slab(u - 0.18, u + 0.18, EAVES + 0.25, EAVES + 1.05, d + 0.5, shade(p.stone, 1.02), 0);
  }
}

// hotel-monnaie.ts:96 the projecting centre: giant Ionic columns, an entablature, statues over
inline void avantCorps(MeshBuilder& out, const palaces::Wall& w, const palaces::Pal& p) {
  // hotel-monnaie.ts:97
  const double mid = w.L / 2;
  // hotel-monnaie.ts:98
  const double proj = 1.9;
  // hotel-monnaie.ts:99
  const double y0 = BASE + 0.4;
  // hotel-monnaie.ts:100
  const double y1 = EAVES - 1.3;
  // hotel-monnaie.ts:101
  const double half = (COLS - 1) * COL_SP / 2;
  // hotel-monnaie.ts:102
  w.slab(mid - half - 1.6, mid + half + 1.6, y0 - 0.5, y0, proj + 0.6, p.trim, 0);
  // hotel-monnaie.ts:103
  for (int i = 0; i < COLS; i++) {
    // hotel-monnaie.ts:104
    const P2 c = w.at(mid - half + i * COL_SP, 0.6 + proj);
    // hotel-monnaie.ts:105
    prism(out, c.x, c.z, y0, y1, 0.8, 10, p.stone, 0, 0.68);
    // hotel-monnaie.ts:106
    prism(out, c.x, c.z, y0 - 0.25, y0 + 0.4, 0.8, 8, p.trim, 0, 0.8);
    // hotel-monnaie.ts:107
    prism(out, c.x, c.z, y1 - 0.4, y1 + 0.1, 0.78, 8, p.trim, 0, 0.78);
  }
  // hotel-monnaie.ts:109
  w.slab(mid - half - 1.3, mid + half + 1.3, y1, EAVES - 0.1, proj + 1.3, shade(p.trim, 1.02), 0);
  // hotel-monnaie.ts:110
  w.slab(mid - half - 1.3, mid + half + 1.3, EAVES - 0.1, EAVES + 0.35, proj + 1.3, p.trim, 0);
  // hotel-monnaie.ts:111 the dark loggia behind the columns, and the statues on the balustrade over each column
  // hotel-monnaie.ts:112
  w.rect(mid - half, mid + half, y0 + 0.4, y1 - 0.3, shade(p.stone, 0.8), 0.55);
  // hotel-monnaie.ts:113
  for (int i = 0; i < COLS; i++) {
    // hotel-monnaie.ts:114
    const P2 c = w.at(mid - half + i * COL_SP, proj + 0.6);
    // hotel-monnaie.ts:115
    block(out, c.x - 0.45, c.x + 0.45, c.z - 0.45, c.z + 0.45, EAVES + 0.35, EAVES + 2.9, shade(p.stone, 0.95));
    // hotel-monnaie.ts:116
    boxAlong(out, c.x, EAVES + 3.5, c.z, 0.3, 0.6, 0.3, 0, shade(p.stone, 0.9));
  }
}

}  // namespace hotel_monnaie_ts

// hotel-monnaie.ts:27 hotelMonnaie
inline void hotelMonnaie(MeshBuilder& out, const Fit& fit) {
  // hotel-monnaie.ts:28
  const palaces::Pal p = palaces::palette("#d9cdb4", "#4b5359");
  // hotel-monnaie.ts:29
  const Ring ring0 = (fit.ring && fit.ring->size() > 2) ? *fit.ring : palaces::pts({-fit.hx, -fit.hz, fit.hx, -fit.hz, fit.hx, fit.hz, -fit.hx, fit.hz});
  // hotel-monnaie.ts:30
  Ring outer = hotel_monnaie_ts::area(ring0) > 0 ? ring0 : Ring(ring0.rbegin(), ring0.rend());
  // hotel-monnaie.ts:31
  std::vector<Ring> holes;
  if (fit.holes) {
    for (const Ring& h : *fit.holes) holes.push_back(hotel_monnaie_ts::area(h) < 0 ? h : Ring(h.rbegin(), h.rend()));
  }
  // hotel-monnaie.ts:32-34
  std::vector<Ring> rings;
  rings.push_back(outer);
  for (const Ring& h : holes) rings.push_back(h);
  palaces::ExtrudeOpts eo;
  eo.eaves = hotel_monnaie_ts::EAVES;
  eo.bay = hotel_monnaie_ts::BAY;
  eo.win = 1.5;
  eo.rise = 3.2;
  eo.inset = 2.6;
  eo.dormers = false;
  eo.storeys = {hotel_monnaie_ts::storey(0.5, 3.4), hotel_monnaie_ts::storey(7.8, 5.6), hotel_monnaie_ts::storey(14.8, 3.4)};
  palaces::extrude(out, rings, p, eo);
  // hotel-monnaie.ts:35 the river front: the edges that face -z, the most forward of them the centre
  std::vector<EdgeAt> all;
  for (size_t i = 0; i < outer.size(); i++) all.push_back(edgeAt(outer, (int)i));
  // hotel-monnaie.ts:36
  auto sideLen = [&all](double sg) {
    double t = 0;
    for (const EdgeAt& e : all) if (e.nz * sg > 0.9 && e.L > 2) t = t + e.L;
    return t;
  };
  // hotel-monnaie.ts:38
  const double sg = sideLen(-1) >= sideLen(1) ? -1 : 1;
  // hotel-monnaie.ts:39
  std::vector<EdgeAt> edges;
  for (const EdgeAt& e : all) if (e.nz * sg > 0.9 && e.L > 2) edges.push_back(e);
  // hotel-monnaie.ts:40
  if (edges.empty()) return;
  // hotel-monnaie.ts:42-47 runs of collinear front edges (OSM breaks the centre into two)
  struct Run { P2 a, b; double L; };
  std::vector<Run> runs;
  for (const EdgeAt& e : edges) {
    Run* r = runs.empty() ? nullptr : &runs.back();
    const double dx = r ? r->b.x - r->a.x : 0, dz = r ? r->b.z - r->a.z : 0;
    if (r && std::fabs(dx * e.tz - dz * e.tx) / (r->L ? r->L : 1) < 0.03 && jsHypot({e.a.x - r->b.x, e.a.z - r->b.z}) < 0.5) {
      r->b = e.b;
      r->L = jsHypot({r->b.x - r->a.x, r->b.z - r->a.z});
    } else {
      runs.push_back(Run{e.a, e.b, e.L});
    }
  }
  // hotel-monnaie.ts:48
  const P2 A = runs[0].a, B = runs.back().b;
  // hotel-monnaie.ts:50
  const double mid = (A.x + B.x) / 2;
  // hotel-monnaie.ts:51
  std::vector<Run> cand;
  for (const Run& r : runs) if (r.L > 15 && r.L < 45) cand.push_back(r);
  // hotel-monnaie.ts:52 the centre: the run of 15 m or more nearest the middle of the front (JS sort is stable)
  std::vector<Run> pool = cand.empty() ? runs : cand;
  std::stable_sort(pool.begin(), pool.end(), [mid](const Run& p1, const Run& q1) {
    return std::fabs((p1.a.x + p1.b.x) / 2 - mid) < std::fabs((q1.a.x + q1.b.x) / 2 - mid);
  });
  const Run centre = pool[0];
  // hotel-monnaie.ts:53
  const Rgb iron = {0.12, 0.12, 0.12};
  // hotel-monnaie.ts:54-57
  for (const EdgeAt& e : edges) {
    const palaces::Wall w = palaces::wallOn(out, e.a, e.b);
    hotel_monnaie_ts::front(w, p, iron);
  }
  // hotel-monnaie.ts:58
  if (centre.L > 14) hotel_monnaie_ts::avantCorps(out, palaces::wallOn(out, centre.a, centre.b), p);
}

}  // namespace geo
