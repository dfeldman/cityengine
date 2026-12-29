// flat_rooftops.hpp — PORT-ONLY: what stands against the sky on San Francisco's ordinary buildings (OWNER-LIST C1, H9): false fronts (flat, stepped, curved, pointed), tile fringes,
// gables and hips over any outline (a roof is the lowest of a few planes, the outline is cut where they meet), and on flat roofs a stair house, chimney, vents, tank, plant, solar panels near enough to the front to show from the street.
// All of it lies on top of the flat roof buildBuildingRaw has already drawn. city_buildings.hpp switches it on for one building at a time (ON).
#pragma once
#include <array>
#include <cmath>
#include <map>
#include <string>
#include <vector>
#include "facade.hpp"
#include "roofs.hpp"
#include "bay_houses.hpp"

namespace geo {
inline V3 rgb(const std::string& hex);   // (buildings.hpp)
namespace flat_rooftops {
TUNE(double, SFR_ON, 1);                  // 0: the flat tops as they were
TUNE(double, SFR_PITCH, 0.62); TUNE(double, SFR_RISE, 3.0); TUNE(double, SFR_LOW, 0.30);   // rise over half the breadth; m at most; the same for a low roof behind a false front
TUNE(double, SFR_WIDE, 13); TUNE(double, SFR_TALL, 14.5);        // m: no pitched roof on a broader or a taller house
TUNE(double, SFR_FRONT_DEEP, 2.6);        // m: what stands no further back than this belongs to the front
TUNE(double, SFR_OTHER, 0.55);   // the Victorians that give up facade.hpp's front gable for one of these
TUNE(double, SFR_THICK, 0.22); TUNE(double, SFR_FRINGE, 0.55); TUNE(double, SFR_EAVE, 0.32);
TUNE(double, SFR_STAIR, 0.38); TUNE(double, SFR_CHIMNEY, 0.42); TUNE(double, SFR_VENTS, 0.85); TUNE(double, SFR_SOLAR, 0.13); TUNE(double, SFR_TANK, 0.16);   // shares of the roofs
inline thread_local bool ON = false;
inline std::map<std::string, int>* LOG = nullptr;   // tests only (one thread)
inline V3 shadeColour(const V3& c, double k) { return {c[0] * k, c[1] * k, c[2] * k}; }
struct Top { std::string pitched, front; bool low = false, fringe = false; };   // "", "gabled", "hipped"; "", "flat", "stepped", "curved", "pointed"
/** what a house wears, by its style (which the map gives by district and age) */
inline Top topOf(const std::string& s, double seed) {
  const double a = bay_houses::hash01(seed, 0x7a01), b = bay_houses::hash01(seed, 0x7a02); Top t;
  if (s == "victorian" || s == "capecod") { if (a < .42) { t.pitched = "gabled"; } else if (a < .52) t.pitched = "hipped"; else if (a < .92) { t.front = b < .45 ? "flat" : b < .75 ? "pointed" : "stepped"; t.low = b < .45; } }
  else if (s == "edwardian") { if (a < .16) t.pitched = "gabled"; else if (a < .30) t.pitched = "hipped"; else if (a < .90) { t.front = b < .4 ? "flat" : b < .65 ? "stepped" : b < .85 ? "curved" : "pointed"; t.low = b < .4; } }
  else if (s == "stucco" || s == "presidioStucco") { if (a < .30) t.fringe = true; else if (a < .44) t.pitched = "gabled"; else if (a < .52) t.pitched = "hipped"; else if (a < .92) t.front = b < .40 ? "curved" : b < .75 ? "stepped" : "pointed"; }
  else if (s == "flatsstucco" || s == "aptmed" || s == "shopflatsstucco") { if (a < .45) t.fringe = true; else if (a < .85) t.front = b < .6 ? "curved" : "stepped"; }
  else if (s == "shopflats" || s == "storefront" || s == "brick" || s == "wharf") { if (a < .60) t.front = b < .55 ? "stepped" : b < .8 ? "flat" : "pointed"; }
  return t;
}
struct Pen { MeshBuilder& out; void quad(V3 a, V3 b, V3 c, V3 d, const V3& n, const V3& tint, double kind) {   // turned the way the walls are: the cross of its first sides against its normal
    const V3 p{c[0] - a[0], c[1] - a[1], c[2] - a[2]}, q{d[0] - b[0], d[1] - b[1], d[2] - b[2]}; const double k = (p[1] * q[2] - p[2] * q[1]) * n[0] + (p[2] * q[0] - p[0] * q[2]) * n[1] + (p[0] * q[1] - p[1] * q[0]) * n[2]; if (k > 0) std::swap(b, d);
    const bool flat = std::fabs(n[1]) > .5; const double hx = flat ? 1 : std::fabs(n[2]), hz = flat ? 0 : std::fabs(n[0]); const auto uv = [&](const V3& v) { return V2{(v[0] * hx + v[2] * hz) / 2.4, (flat ? v[2] : v[1]) / 2.4}; };
    out.quad({a, b, c, d}, n, {uv(a), uv(b), uv(c), uv(d)}, tint, kind); } };
inline void tri(MeshBuilder& out, const V3& a, const V3& b, const V3& c, const V3& n, const V3& tint, double kind) { Pen{out}.quad(a, b, c, c, n, tint, kind); }
/** a pipe: four sides and a dark top */
inline void pipe(MeshBuilder& out, double x, double z, double y0, double y1, double r, const V3& c) { Pen p{out}; V3 t[4]; for (int i = 0; i < 4; i++) { const double a = i * M_PI / 2, b = a + M_PI / 2, m = a + M_PI / 4; t[i] = {x + std::sin(a) * r, y1, z + std::cos(a) * r}; p.quad({x + std::sin(a) * r, y0, z + std::cos(a) * r}, {x + std::sin(b) * r, y0, z + std::cos(b) * r}, {x + std::sin(b) * r, y1, z + std::cos(b) * r}, t[i], {std::sin(m), 0, std::cos(m)}, c, 0); } p.quad(t[0], t[1], t[2], t[3], {0, 1, 0}, {c[0] * .3, c[1] * .3, c[2] * .3}, 0); }
struct Plane { double a, b, c; double at(const P2& p) const { return a * p.x + b * p.z + c; } };
inline Ring cut(const Ring& r, const Plane& p, const Plane& q) { Ring o; for (size_t i = 0; i < r.size(); i++) { const P2 &a = r[i], &b = r[(i + 1) % r.size()]; const double f = p.at(a) - q.at(a), g = p.at(b) - q.at(b); if (f <= 1e-9) o.push_back(a); if ((f < -1e-9 && g > 1e-9) || (f > 1e-9 && g < -1e-9)) { const double t = f / (f - g); o.push_back({a.x + (b.x - a.x) * t, a.z + (b.z - a.z) * t}); } } return o; }
inline bool inside(const Ring& r, double x, double z) { bool in = false; for (size_t i = 0, j = r.size() - 1; i < r.size(); j = i++) if ((r[i].z > z) != (r[j].z > z) && x < (r[j].x - r[i].x) * (z - r[i].z) / (r[j].z - r[i].z) + r[i].x) in = !in; return in; }

/** a flat roof's own covering: tar, gravel, grey felt, silver paint */
inline V3 flatOf(const V3& c, double seed) { const double k = .42 + .62 * bay_houses::hash01(seed, 0x7a05), w = (bay_houses::hash01(seed, 0x7a06) - .5) * .08; return {c[0] * (k + w), c[1] * k, c[2] * (k - w)}; }
/** foot: the wall with the house's door; gabled: that wall has drawn a gable of its own (facade.hpp gableOn); eaves: the top of the walls */
inline void build(MeshBuilder& out, const Ring& ring, bool holes, const FacadePlan& plan, int foot, bool gabled, double eaves, double seed) {
  if (SFR_ON < .5 || foot < 0 || ring.size() < 3) return; const size_t n = ring.size(); const P2 A = ring[(size_t)foot], B = ring[((size_t)foot + 1) % n]; const double L = std::hypot(B.x - A.x, B.z - A.z); if (L < 2) return;
  const double ccw = area2(ring) > 0 ? 1 : -1, ux = (B.x - A.x) / L, uz = (B.z - A.z) / L, nx = uz * ccw, nz = -ux * ccw;   // (n: out of the front)
  const auto U = [&](const P2& p) { return (p.x - A.x) * ux + (p.z - A.z) * uz; }; const auto D = [&](const P2& p) { return -((p.x - A.x) * nx + (p.z - A.z) * nz); };   // along the front; back from it
  double u0 = 1e9, u1 = -1e9, d0 = 1e9, d1 = -1e9; for (const P2& p : ring) { u0 = std::min(u0, U(p)); u1 = std::max(u1, U(p)); d0 = std::min(d0, D(p)); d1 = std::max(d1, D(p)); }
  const double wide = u1 - u0, deep = d1 - d0, area = std::fabs(area2(ring)) * .5; const Style& st = style(plan.style); const double rise = plan.dress ? plan.dress->parapet : 0; const bool capped = !(plan.dress && plan.dress->cap == "overhang");
  const double y0 = eaves + (capped ? st.cornice.height * .35 + rise : 0); const double tall = plan.height, low = eaves - y0 - .02; Pen pen{out};   // (low: down to the wall's own top: a short piece of the front has no cornice, and the sky showed under what stood over it)
  Top t = topOf(plan.style, seed); const V3 wallC = rgb(plan.palette.wall), trim = rgb(plan.palette.trim); const V3 up{0, 1, 0};
  if (gabled) t = Top{};   // (it has its roofline already)
  if (deep < 4 || area < 30) return; if (wide > SFR_WIDE || tall > SFR_TALL || holes || wide < 3.4 || rise > .8 || area < .5 * wide * deep) { t.pitched.clear(); t.low = false; } if (wide > 26 || tall > 24) t.front.clear(); if (tall > 18) t.fringe = false;
  const bool tiles = plan.style == "stucco" || plan.style == "flatsstucco" || plan.style == "presidioStucco"; const double h3 = bay_houses::hash01(seed, 0x7a03), h4 = bay_houses::hash01(seed, 0x7a04);
  const V3 tileC = h3 < .5 ? V3{.35, .165, .10} : V3{.30, .165, .115}, shingle = h3 < .4 ? V3{.27, .27, .29} : h3 < .75 ? V3{.33, .29, .25} : V3{.24, .29, .27};
  std::vector<size_t> face; for (size_t i = 0; i < n; i++) { const P2 &p = ring[i], &q = ring[(i + 1) % n]; const double l = std::hypot(q.x - p.x, q.z - p.z); if (l > .05 && D(p) < SFR_FRONT_DEEP && D(q) < SFR_FRONT_DEEP) face.push_back(i); }   // the pieces of the front with the sides of its bays
  const auto say = [&](const std::string& k) { if (LOG) (*LOG)[k]++; };
  // a gable or a hip
  double top = 0; if (!t.pitched.empty() || t.low) {
    const double half = wide / 2, pitch = t.low ? (double)SFR_LOW : (double)SFR_PITCH * (tiles ? .8 : 1) * (.85 + .3 * h4), H = std::min((double)SFR_RISE, half * pitch), k = H / half; const bool hip = t.pitched == "hipped" || t.low;
    const auto plane = [&](double gu, double gd, double c) { return Plane{gu * ux - gd * nx, gu * uz - gd * nz, c - gu * (A.x * ux + A.z * uz) + gd * (A.x * nx + A.z * nz)}; };   // gu a metre along, gd a metre back
    std::vector<Plane> ps{plane(k, 0, -k * u0), plane(-k, 0, k * u1)}; if (hip) { ps.push_back(plane(0, k, -k * d0)); ps.push_back(plane(0, -k, k * d1)); }
    const V3 c = tiles ? tileC : shingle; const double kind = tiles ? (double)ROOF_KIND_TILE : (double)ROOF_KIND_SLATE; const auto H_ = [&](const P2& p) { double h = 1e9; for (const Plane& q : ps) h = std::min(h, q.at(p)); return std::max(0.0, h); }; top = H;
    for (size_t i = 0; i < ps.size(); i++) { Ring r = ring; for (size_t j = 0; j < ps.size() && r.size() > 2; j++) if (j != i) r = cut(r, ps[i], ps[j]); if (r.size() < 3) continue; const double m = std::sqrt(1 + ps[i].a * ps[i].a + ps[i].b * ps[i].b); const V3 nn{-ps[i].a / m, 1 / m, -ps[i].b / m};
      const auto idx = earcutRing(r); for (size_t q = 0; q + 2 < idx.size(); q += 3) { V3 v[3]; for (int e = 0; e < 3; e++) { const P2& p = r[idx[q + e]]; v[e] = {p.x, y0 + std::max(0.0, ps[i].at(p)), p.z}; } tri(out, v[0], v[1], v[2], nn, c, kind); } }
    for (size_t i = 0; i < n; i++) { const P2 a = ring[i], b = ring[(i + 1) % n]; const double l = std::hypot(b.x - a.x, b.z - a.z); if (l < .05) continue; const double ox = (b.z - a.z) / l * ccw, oz = -(b.x - a.x) / l * ccw; std::vector<double> cutAt{0, 1};
      for (size_t p = 0; p < ps.size(); p++) for (size_t q = 0; q < p; q++) { const double f = ps[p].at(a) - ps[q].at(a), g = ps[p].at(b) - ps[q].at(b); if (f * g < 0) cutAt.push_back(f / (f - g)); } std::sort(cutAt.begin(), cutAt.end());
      for (size_t j = 0; j + 1 < cutAt.size(); j++) { const double s = cutAt[j], e = cutAt[j + 1]; if (e - s < 1e-4) continue; const P2 p{a.x + (b.x - a.x) * s, a.z + (b.z - a.z) * s}, q{a.x + (b.x - a.x) * e, a.z + (b.z - a.z) * e}; const double hp = H_(p), hq = H_(q); if (hp < .02 && hq < .02) continue;
        pen.quad({p.x, y0 + low, p.z}, {q.x, y0 + low, q.z}, {q.x, y0 + hq, q.z}, {p.x, y0 + hp, p.z}, {ox, 0, oz}, wallC, 0);
        if (std::fabs(ox * nx + oz * nz) > .9 && !t.low) {   // the raking board and the roof's edge over it
          const double E = SFR_EAVE, w = .26; const P2 p2{p.x + ox * E, p.z + oz * E}, q2{q.x + ox * E, q.z + oz * E}; pen.quad({p2.x, y0 + hp - w + .05, p2.z}, {q2.x, y0 + hq - w + .05, q2.z}, {q2.x, y0 + hq + .05, q2.z}, {p2.x, y0 + hp + .05, p2.z}, {ox, 0, oz}, trim, 0);
          pen.quad({p.x, y0 + hp + .05, p.z}, {q.x, y0 + hq + .05, q.z}, {q2.x, y0 + hq + .05, q2.z}, {p2.x, y0 + hp + .05, p2.z}, up, c, kind); pen.quad({p.x, y0 + hp - .1, p.z}, {q.x, y0 + hq - .1, q.z}, {q2.x, y0 + hq - .1, q2.z}, {p2.x, y0 + hp - .1, p2.z}, {0, -1, 0}, shadeColour(trim, .7), 0); } } }
    say(t.low ? "low roof behind" : t.pitched);
    if (!hip && wide > 5) { const P2 m{(A.x + ux * (u0 + u1) / 2) + nx * .03, (A.z + uz * (u0 + u1) / 2) + nz * .03}; const double s = std::min(.45, H * .22), y = y0 + H * .42; const auto pt = [&](double a, double b, double o) { return V3{m.x + ux * a + nx * o, y + b, m.z + uz * a + nz * o}; };   // the attic's small louvre
      for (size_t i : face) { const P2 &p = ring[i], &q = ring[(i + 1) % n]; const double a = std::min(U(p), U(q)), b = std::max(U(p), U(q)), mid = (u0 + u1) / 2; if (a < mid - s && b > mid + s && std::fabs(D(p) - D(q)) < .1) { const double o = -(D(p) + D(q)) / 2; pen.quad(pt(-s - .09, -.09, o), pt(s + .09, -.09, o), pt(s + .09, s * 2 + .09, o), pt(-s - .09, s * 2 + .09, o), {nx, 0, nz}, trim, 0); pen.quad(pt(-s, 0, o + .02), pt(s, 0, o + .02), pt(s, s * 2, o + .02), pt(-s, s * 2, o + .02), {nx, 0, nz}, {.13, .13, .13}, 0); break; } } }
  }
  // a false front: a wall above the wall, its outline a function of the way along the front, so it follows the bays
  if (!t.front.empty()) {
    const double H = (t.front == "flat" ? .75 : 1.0) * (.85 + .5 * h4) * (wide < 5 ? .8 : 1) + (t.low ? .15 : 0), mid = (u0 + u1) / 2, half = wide / 2; std::vector<std::pair<double, double>> pts;   // (from the middle outward, 0 to 1; height)
    if (t.front == "flat") pts = {{0, H}, {1, H}}; else if (t.front == "stepped") pts = {{0, H}, {.40, H}, {.402, H * .62}, {.74, H * .62}, {.742, H * .28}, {1, H * .28}}; else if (t.front == "pointed") pts = {{0, H * 1.15}, {.55, H * .45}, {.552, H * .30}, {1, H * .30}};
    else { for (int i = 0; i <= 4; i++) { const double x = i / 4.0; pts.push_back({x * .52, H * (.42 + .58 * std::sqrt(1 - x * x * .98))}); } pts.push_back({.60, H * .30}); pts.push_back({.88, H * .26}); pts.push_back({.90, H * .42}); pts.push_back({1, H * .42}); }
    const auto hAt = [&](double u) { const double x = std::min(1.0, std::fabs(u - mid) / half); for (size_t i = 0; i + 1 < pts.size(); i++) if (x <= pts[i + 1].first) { const double w = pts[i + 1].first - pts[i].first; return pts[i].second + (pts[i + 1].second - pts[i].second) * (w > 0 ? (x - pts[i].first) / w : 0); } return pts.back().second; };
    for (size_t i : face) { const P2 a = ring[i], b = ring[(i + 1) % n]; const double l = std::hypot(b.x - a.x, b.z - a.z), ox = (b.z - a.z) / l * ccw, oz = -(b.x - a.x) / l * ccw, ua = U(a), ub = U(b); std::vector<double> c{0, 1}; if (std::fabs(ub - ua) > .05) for (const auto& p : pts) for (double s : {-1.0, 1.0}) { const double f = (mid + s * p.first * half - ua) / (ub - ua); if (f > .001 && f < .999) c.push_back(f); } std::sort(c.begin(), c.end());
      for (size_t j = 0; j + 1 < c.size(); j++) { if (c[j + 1] - c[j] < 1e-5) continue; const double e = 1e-6; const auto P = [&](double f, double o, double h) { return V3{a.x + (b.x - a.x) * f + ox * o, y0 + h, a.z + (b.z - a.z) * f + oz * o}; }; const double s = c[j], q = c[j + 1], hs = hAt(ua + (ub - ua) * (s + e)), hq = hAt(ua + (ub - ua) * (q - e)), T = -SFR_THICK;
        pen.quad(P(s, .02, low), P(q, .02, low), P(q, .02, hq), P(s, .02, hs), {ox, 0, oz}, wallC, 0); pen.quad(P(s, T, low), P(q, T, low), P(q, T, hq), P(s, T, hs), {-ox, 0, -oz}, shadeColour(wallC, .85), 0);
        const double run = (q - s) * l, sl = std::hypot(run, hq - hs), k = (hq > hs ? -1 : 1) * std::fabs(hq - hs) / sl; pen.quad(P(s, .10, hs + .02), P(q, .10, hq + .02), P(q, T - .04, hq + .02), P(s, T - .04, hs + .02), {(b.x - a.x) / l * k, run / sl, (b.z - a.z) / l * k}, trim, 0);   // (the coping; at a step its upright)
        if (run > .02) { pen.quad(P(s, .10, hs - .16), P(q, .10, hq - .16), P(q, .10, hq + .02), P(s, .10, hs + .02), {ox, 0, oz}, trim, 0); } }
      for (int e = 0; e < 2; e++) { const P2& v = e ? b : a; const double h = hAt(U(v)), k = e ? 1 : -1, tx = (b.x - a.x) / l * k, tz = (b.z - a.z) / l * k; pen.quad({v.x + ox * .10, y0 + low, v.z + oz * .10}, {v.x - ox * SFR_THICK, y0 + low, v.z - oz * SFR_THICK}, {v.x - ox * SFR_THICK, y0 + h, v.z - oz * SFR_THICK}, {v.x + ox * .10, y0 + h, v.z + oz * .10}, {tx, 0, tz}, wallC, 0); } }
    say("false front " + t.front);
  }
  // the Sunset's and the Marina's fringe of tiles over the front
  if (t.fringe) { const double w = SFR_FRINGE; for (size_t i : face) { const P2 a = ring[i], b = ring[(i + 1) % n]; const double l = std::hypot(b.x - a.x, b.z - a.z), ox = (b.z - a.z) / l * ccw, oz = -(b.x - a.x) / l * ccw; if (ox * nx + oz * nz < .3) continue; const auto P = [&](double t2, double o, double y) { return V3{a.x + (b.x - a.x) / l * t2 + ox * o, y0 + y, a.z + (b.z - a.z) / l * t2 + oz * o}; };
      pen.quad(P(0, .02, low), P(l, .02, low), P(l, .02, .33), P(0, .02, .33), {ox, 0, oz}, wallC, 0); pen.quad(P(0, w, -.18), P(l, w, -.18), P(l, .03, .34), P(0, .03, .34), {ox * .62, .78, oz * .62}, tileC, ROOF_KIND_TILE); pen.quad(P(0, -.25, .10), P(l, -.25, .10), P(l, .03, .34), P(0, .03, .34), {-ox * .62, .78, -oz * .62}, tileC, ROOF_KIND_TILE); pen.quad(P(0, w, -.27), P(l, w, -.27), P(l, w, -.18), P(0, w, -.18), {ox, 0, oz}, shadeColour(tileC, .7), 0); pen.quad(P(0, 0, -.27), P(l, 0, -.27), P(l, w, -.27), P(0, w, -.27), {0, -1, 0}, shadeColour(trim, .6), 0);
      for (int e = 0; e < 2; e++) { const double q = e ? l : 0, k = e ? 1 : -1; pen.quad(P(q, 0, -.27), P(q, w, -.27), P(q, w, -.18), P(q, .03, .34), {(b.x - a.x) / l * k, 0, (b.z - a.z) / l * k}, wallC, 0); } } say("tile fringe"); }
  if (t.pitched.empty() && t.front.empty() && !t.fringe) say(gabled ? "front gable (facade)" : "plain edge");
  // what stands on the roof, near the front or by a side wall
  const double yaw = std::atan2(ux, uz) - M_PI / 2; int gear = 0; uint32_t salt = 0x7b00; const auto rnd = [&] { return bay_houses::hash01(seed, salt++); };
  const auto spot = [&](double w, double d, double from, double to, bool side, P2& at) { for (int k = 0; k < 6; k++) { const double edge = u0 + w / 2 + .35, u = side ? (rnd() < .5 ? edge : u1 - w / 2 - .35) : edge + rnd() * std::max(0.0, wide - w - .7), b = d0 + from + d / 2 + rnd() * std::max(0.0, std::min(to, deep * .8) - from); bool ok = true; for (double i : {-.5, .5}) for (double j : {-.5, .5}) ok = ok && inside(ring, A.x + ux * (u + i * w) - nx * (b + j * d), A.z + uz * (u + i * w) - nz * (b + j * d)); if (ok) { at = {A.x + ux * u - nx * b, A.z + uz * u - nz * b}; return true; } } return false; };
  const bool pitched = !t.pitched.empty() || t.low, big = area > 260 || tall > 13, works = plan.style == "brick" || plan.style == "bauhaus" || plan.style == "storefront" || plan.style == "brutalist" || plan.style == "wharf"; P2 q; const V3 galv{.52, .53, .54}, dark{.16, .16, .17};
  const double base = eaves - .05;
  if (rnd() < SFR_CHIMNEY && !works && !gabled && tall < 16 && plan.ground != "glazed" && plan.style != "towerblock") if (spot(.62, .48, 2, 8, true, q)) { const double y = y0 + (pitched ? .9 : 0) + 1.1 + rnd() * .5; const V3 c = rnd() < .55 ? V3{.42, .23, .17} : wallC; box(out, q.x, q.z, base, y, .62, .48, yaw, c); box(out, q.x, q.z, y, y + .1, .74, .60, yaw, shadeColour(c, .8)); pipe(out, q.x, q.z, y + .1, y + .42, .13, {.45, .25, .18}); gear++; say("chimney"); }
  if (!pitched) {
    if (rnd() < SFR_STAIR * (big ? 1.7 : 1) * (tall > 5.5 ? 1 : .3) && wide > 4.6) if (spot(2.3, 3.1, 2.8, big ? 9 : 6.5, true, q)) { const double y = eaves + 2.35; box(out, q.x, q.z, base, y, 2.3, 3.1, yaw, shadeColour(wallC, .92)); box(out, q.x, q.z, y, y + .12, 2.5, 3.3, yaw, trim); const P2 f{q.x + nx * 1.57, q.z + nz * 1.57}; const auto p = [&](double a, double b) { return V3{f.x + ux * a, eaves + b, f.z + uz * a}; }; pen.quad(p(-.42, .1), p(.42, .1), p(.42, 2.05), p(-.42, 2.05), {nx, 0, nz}, {.30, .31, .30}, 0); gear++; say("stair house"); }
    if (tall > 11 && rnd() < SFR_TANK * (works ? 1.6 : 1) && wide > 7) if (spot(2.8, 2.8, 3, 9, false, q)) { for (double i : {-1.0, 1.0}) for (double j : {-1.0, 1.0}) box(out, q.x + ux * i - nx * j, q.z + uz * i - nz * j, base, eaves + 2.1, .14, .14, yaw, dark); box(out, q.x, q.z, eaves + 2.0, eaves + 2.15, 2.6, 2.6, yaw, dark); cylinder(out, q.x, q.z, eaves + 2.15, eaves + 4.7, 1.3, {.33, .25, .18}); cone(out, q.x, q.z, eaves + 4.7, eaves + 5.5, 1.25, {.26, .22, .19}); gear++; say("water tank"); }
    if ((works || big) && rnd() < .7) for (int k = 0, m = 1 + (int)(rnd() * 3); k < m; k++) if (spot(1.9, 1.4, 2.4, 12, false, q)) { const double h = 1.0 + rnd() * .7; box(out, q.x, q.z, base, eaves + h, 1.9, 1.4, yaw, galv); pipe(out, q.x, q.z, eaves + h, eaves + h + .16, .55, dark); gear++; say("plant"); }
    if (!works && rnd() < SFR_SOLAR) if (spot(std::min(4.2, wide - 1.6), 1.7, 2.2, 6, false, q)) { const double w = std::min(4.2, wide - 1.6) / 2; const auto p = [&](double a, double b, double y) { return V3{q.x + ux * a - nx * b, eaves + y, q.z + uz * a - nz * b}; }; pen.quad(p(-w, -.8, .35), p(w, -.8, .35), p(w, .8, 1.15), p(-w, .8, 1.15), {nx * .45, .89, nz * .45}, {.035, .05, .10}, 0); pen.quad(p(-w, -.8, .30), p(w, -.8, .30), p(w, .8, 1.10), p(-w, .8, 1.10), {-nx * .45, -.89, -nz * .45}, galv, 0); gear++; say("solar"); }
  }
  if (rnd() < SFR_VENTS) for (int k = 0, m = 1 + (int)(rnd() * 3); k < m; k++) if (spot(.3, .3, 1.0, 5, false, q)) { const double r = .05 + rnd() * .07, y = y0 + (pitched ? top * .9 : 0) + .45 + rnd() * .7; pipe(out, q.x, q.z, base, y, r, rnd() < .6 ? galv : V3{.62, .61, .58}); if (r > .085) pipe(out, q.x, q.z, y + .04, y + .16, r * 1.9, galv); gear++; say("vent"); }
  if (gear) say("(roofs with something on them)");
}
}  // namespace flat_rooftops
}  // namespace geo
