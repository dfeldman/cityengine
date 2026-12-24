#pragma once
// relief — the small ornament of a custom building, drawn and not built (shaders/wall-relief.gdshaderinc). After a builder is done its upright rectangles are read: which are panes, which are wall behind them.
// Round a pane goes one thin carrier (2 triangles; 8 where the pane lies back in the wall) that the shader carves into a surround, a lintel, a sill with its shadow; along a floor a string course, under
// the eaves dentils, down the wall a rainwater pipe. Where the builder already made such a part of its own nothing is laid. A building gets it by its numbers in reliefTable(), or by the rule for its material.
// Such panes get 60 added to uv.x.
// The carrier: uv.x = -(100 + 4 kind) + 0..1 along, uv.y 0..1 up; its size comes from the uv's slope, so the margins below are the shader's WR_ ones too.
#include <algorithm>
#include <cmath>
#include <cstdlib>
#include <map>
#include <string>
#include <unordered_map>
#include <vector>
#include "../mesh_builder.hpp"
#include "../tune.hpp"
#include "models.hpp"
namespace geo {
namespace wallwork {
enum Kind : int { PLAIN = 0, MOULDED, HOODED, STRING, DENTILS, PIPE, DOOR, CARVED };   // surrounds: lintel and sill; architrave with keystone; ... with a hood; then strips; a door's leaves (drawn by lmDoor of landmark-surface.gdshaderinc)
constexpr double SIDE = 0.34, HEAD = 0.52, FOOT = 0.42, STRING_H = 0.50, DENTIL_H = 0.55, PIPE_W = 0.36;   // the shader's WR_SIDE ...
TUNE(double, RELIEF_OUT, 0.012);   // how far a carrier stands before its wall, m
TUNE(double, RELIEF_TOP, 45.0);   // windows higher over the foot than this get none: nobody sees a sill up there
TUNE(double, RELIEF_PIPE_EVERY, 16.0); TUNE(double, RELIEF_STRING_LEAST, 3.0); TUNE(double, DOOR_LOW, 1.7); TUNE(double, DOOR_FRONT, 6.0);   // a door's foot is no higher than this over the ground; a front narrower than this gets no door of its own
/** what one building gets: the surround of its windows (-1 none), string courses (0 none, 1 over the ground floor, 2 at every floor), dentils under the eaves, rainwater pipes */
struct Style { int window = PLAIN, strings = 0; bool dentils = false, pipes = true, sashes = true; };
struct Rect { double t0, t1, y0, y1, d; double c[4]; bool pane; uint32_t v[4]; };
struct Face { double nx, nz; std::vector<Rect> r; };
inline bool paneColour(double r, double g, double b, double tag) {
  static const double GLASS = surfaceTag("glass"); if (std::fabs(tag - GLASS) < 1e-6) return true; if (tag != 0) return false;
  const double hi = std::max({r, g, b}), lo = std::min({r, g, b}), sat = (hi - lo) / std::max(hi, .01), L = .3 * r + .59 * g + .11 * b, cool = b / std::max(r, .004);
  return cool > 1.03 && L > .125 && (L < .34 || (cool > 1.10 && L < .62)) && sat < .5 && g > .92 * r;   // (landmark-surface.gdshaderinc lmLook)
}
/** the upright rectangles of a mesh, by the way they face */
inline std::map<int, Face> faces(const MeshBuilder& mb) {
  std::map<int, Face> out;
  for (size_t i = 0; i + 5 < mb.indices.size(); i += 3) {
    const uint32_t* q = &mb.indices[i]; const double* n = &mb.normals[q[0] * 3]; if (std::fabs(n[1]) > 0.05) continue;
    uint32_t v[4] = {q[0], q[1], q[2], 0}; int extra = 0; for (int k = 3; k < 6; k++) if (q[k] != q[0] && q[k] != q[1] && q[k] != q[2]) { v[3] = q[k]; extra++; } if (extra != 1) continue;
    const double l = std::hypot(n[0], n[2]); if (l < 0.5) continue; const double nx = n[0] / l, nz = n[2] / l; Rect r{1e18, -1e18, 1e18, -1e18, 0, {0, 0, 0, 0}, false, {v[0], v[1], v[2], v[3]}}; double T[4], Y[4];
    for (int k = 0; k < 4; k++) { const double* p = &mb.positions[v[k] * 3]; T[k] = p[0] * nz - p[2] * nx; Y[k] = p[1]; r.d += 0.25 * (p[0] * nx + p[2] * nz); r.t0 = std::min(r.t0, T[k]); r.t1 = std::max(r.t1, T[k]); r.y0 = std::min(r.y0, Y[k]); r.y1 = std::max(r.y1, Y[k]); }
    if (r.t1 - r.t0 < 0.04 || r.y1 - r.y0 < 0.04) continue; bool box = true;
    for (int k = 0; k < 4; k++) { const double* p = &mb.positions[v[k] * 3]; box = box && std::min(T[k] - r.t0, r.t1 - T[k]) < 0.01 && std::min(Y[k] - r.y0, r.y1 - Y[k]) < 0.01 && std::fabs(p[0] * nx + p[2] * nz - r.d) < 0.01; } if (!box) continue;
    for (int k = 0; k < 4; k++) r.c[k] = mb.colors[q[0] * 4 + (size_t)k]; r.pane = paneColour(r.c[0], r.c[1], r.c[2], r.c[3]);
    const int key = (int)std::lround(std::atan2(nx, nz) * 180 / M_PI) ; Face& f = out[key == -180 ? 180 : key]; if (f.r.empty()) { f.nx = nx; f.nz = nz; } if (std::fabs(f.nx * nx + f.nz * nz) < 0.99999) continue; f.r.push_back(r); i += 3;
  }
  return out;
}
/** the rectangles of a face in boxes of 4 m, to ask what lies at a point */
struct Look {
  const Face& f; std::unordered_map<long long, std::vector<int>> cell; static long long key(double t, double y) { return (long long)std::floor(t / 4) * 100003 + (long long)std::floor(y / 4); }
  explicit Look(const Face& f_) : f(f_) { for (int i = 0; i < (int)f.r.size(); i++) { const Rect& r = f.r[(size_t)i]; for (double t = std::floor(r.t0 / 4) * 4; t <= r.t1; t += 4) for (double y = std::floor(r.y0 / 4) * 4; y <= r.y1; y += 4) cell[key(t, y)].push_back(i); } }
  /** the foremost rectangle at a point between two depths */
  const Rect* at(double t, double y, double lo, double hi) const { const auto it = cell.find(key(t, y)); const Rect* b = nullptr; if (it != cell.end()) for (int i : it->second) { const Rect& r = f.r[(size_t)i]; if (t >= r.t0 && t <= r.t1 && y >= r.y0 && y <= r.y1 && r.d >= lo && r.d <= hi && (!b || r.d > b->d)) b = &r; } return b; }
};
inline void carrier(MeshBuilder& mb, const Face& f, const Rect& wall, int kind, double t0, double t1, double y0, double y1, double u0 = 0, double u1 = 1, double v0 = 0, double v1 = 1) {
  const double d = wall.d + RELIEF_OUT, U = -(100.0 + 4 * kind); auto P = [&](double t, double y) { return V3{f.nx * d + f.nz * t, y, f.nz * d - f.nx * t}; };
  mb.quad({P(t0, y0), P(t1, y0), P(t1, y1), P(t0, y1)}, {f.nx, 0, f.nz}, {V2{U + u0, v0}, V2{U + u1, v0}, V2{U + u1, v1}, V2{U + u0, v1}}, {wall.c[0], wall.c[1], wall.c[2]}, wall.c[3]);
}
struct Count { long doors = 0, given = 0, panes = 0, framed = 0, own = 0, nowall = 0, strings = 0, dentils = 0, pipes = 0; };
/** the doors: what the builder painted as one flat dark board becomes panelled leaves back in the wall; a front of windows with no door gets one, in place of a window down to the ground or on bare wall near its middle */
inline void doors(MeshBuilder& mb, std::map<int, Face>& F, const Style& s, Count& n) {
  static const double PLANKS = surfaceTag("planks"), METAL = surfaceTag("metal"); const double U = -(100.0 + 4 * DOOR);
  static const double PAINT[6][3] = {{.18, .33, .26}, {.18, .27, .42}, {.42, .14, .12}, {.48, .33, .20}, {.46, .53, .49}, {.27, .20, .15}};
  const auto paint = [&](double t, double d) { const double h = std::sin(std::floor(t * 2) * 12.9898 + std::floor(d * 2) * 78.233) * 43758.5453; return PAINT[(int)((h - std::floor(h)) * 5.999)]; };
  const auto leaf = [&](Rect& r, const double* c) { for (int k = 0; k < 4; k++) { const uint32_t v = r.v[k]; const double* p = &mb.positions[v * 3]; const double t = p[0] * mb.normals[v * 3 + 2] - p[2] * mb.normals[v * 3]; mb.uvs[v * 2] = U + (t - r.t0 > (r.t1 - r.t0) / 2 ? 1 : 0); mb.uvs[v * 2 + 1] = p[1] - r.y0 > (r.y1 - r.y0) / 2 ? 1 : 0; if (c) for (int q = 0; q < 3; q++) mb.colors[v * 4 + (size_t)q] = r.c[q] = c[q]; mb.colors[v * 4 + 3] = r.c[3] = PLANKS; } r.pane = false; };
  const auto round = [&](const Face& f, const Look& look, const Rect& r) {   // the moulded surround, where the wall is bare
    if (s.window < 0) return; const double m = (r.y0 + r.y1) / 2, c = (r.t0 + r.t1) / 2; const Rect* W = look.at(r.t0 - .2, m, r.d - .3, r.d + .6); if (!W || W->pane) return;
    for (const auto& q : {std::pair<double, double>{r.t0 - .3, m}, {r.t1 + .06, m}, {r.t1 + .3, m}, {r.t0 - .06, m}, {c, r.y1 + .06}, {c, r.y1 + .45}, {r.t0 - .3, r.y1 + .45}, {r.t1 + .3, r.y1 + .45}}) { const Rect* g = look.at(q.first, q.second, r.d - .3, r.d + .6); if (!g || g->pane || std::fabs(g->d - W->d) > .02) return; }
    const double t0 = r.t0 - SIDE, t1 = r.t1 + SIDE, y0 = r.y0 - FOOT, y1 = r.y1 + HEAD, a = SIDE / (t1 - t0), lo = FOOT / (y1 - y0), hi = 1 - HEAD / (y1 - y0); const int k = s.window == PLAIN ? PLAIN : MOULDED;
    carrier(mb, f, *W, k, t0, t1, r.y1, y1, 0, 1, hi, 1); carrier(mb, f, *W, k, t0, r.t0, r.y0, r.y1, 0, a, lo, hi); carrier(mb, f, *W, k, r.t1, t1, r.y0, r.y1, 1 - a, 1, lo, hi); };
  std::vector<std::pair<int, int>> bare;   // fronts with windows and no door: windows, key
  for (auto& [key_, f] : F) {
    const Look look(f); int panes = 0, gates = 0, had = 0; double t0 = 1e18, t1 = -1e18; std::vector<Rect*> hit;
    for (Rect& r : f.r) { const double w = r.t1 - r.t0, h = r.y1 - r.y0; if (r.pane) { panes++; t0 = std::min(t0, r.t0); t1 = std::max(t1, r.t1); continue; }
      if (w < .7 || w > 4.6 || h < 1.9 || h > 7 || h < .75 * w || h > 5.5 * w || r.y0 > DOOR_LOW || r.y0 < -1.5) continue; const double hi = std::max({r.c[0], r.c[1], r.c[2]}), lo = std::min({r.c[0], r.c[1], r.c[2]}), sat = (hi - lo) / std::max(hi, .01), L = .3 * r.c[0] + .59 * r.c[1] + .11 * r.c[2];
      if (L > .38 || !(r.c[3] == 0 || std::fabs(r.c[3] - PLANKS) < 1e-6 || std::fabs(r.c[3] - METAL) < 1e-6)) continue; const double m = (r.y0 + r.y1) / 2; const Rect *a = look.at(r.t0 - .5, m, r.d - .8, r.d + 1.2), *b = look.at(r.t1 + .5, m, r.d - .8, r.d + 1.2);
      const auto wall = [&](const Rect* q) { return q && !q->pane && .3 * q->c[0] + .59 * q->c[1] + .11 * q->c[2] > L + .08; }; if (!wall(a) || !wall(b)) continue; if (sat < .2 && L < .24) { if (w > 2.7) continue; gates++; } hit.push_back(&r); }
    for (Rect* r : hit) { const double hi = std::max({r->c[0], r->c[1], r->c[2]}), lo = std::min({r->c[0], r->c[1], r->c[2]}); const bool dull = (hi - lo) < .2 * hi && hi < .3; if (dull && gates > 3) continue;   // a row of dark openings is an arcade
      leaf(*r, dull ? paint(r->t0, r->d) : nullptr); round(f, look, *r); n.doors++; had++; }
    if (!had && panes >= 2 && t1 - t0 > DOOR_FRONT) bare.push_back({panes, key_});
  }
  if (s.window < 0 || n.doors) return; std::sort(bare.rbegin(), bare.rend()); if (bare.size() > 2) bare.resize(2);
  for (const auto& [np, key_] : bare) {
    Face& f = F[key_]; const Look look(f); double t0 = 1e18, t1 = -1e18; for (const Rect& r : f.r) if (r.pane) { t0 = std::min(t0, r.t0); t1 = std::max(t1, r.t1); } const double mid = (t0 + t1) / 2; Rect* best = nullptr;
    for (Rect& r : f.r) { const double w = r.t1 - r.t0, h = r.y1 - r.y0; if (!r.pane || r.y0 > .6 || r.y0 < -1 || h < 2 || h > 5 || w < .8 || w > 2.8) continue; const Rect *a = look.at(r.t0 - .2, (r.y0 + r.y1) / 2, r.d - .4, r.d + .8), *b = look.at(r.t1 + .2, (r.y0 + r.y1) / 2, r.d - .4, r.d + .8); if (!a || !b || a->pane || b->pane) continue; if (!best || std::fabs((r.t0 + r.t1) / 2 - mid) < std::fabs((best->t0 + best->t1) / 2 - mid)) best = &r; }
    if (best) { leaf(*best, paint(best->t0, best->d)); round(f, look, *best); n.given++; continue; }
    for (double off = 0; off < (t1 - t0) / 2 - 1; off = off <= 0 ? .25 - off : -off) for (double w : {1.9, 1.2}) { const double t = mid + off; const Rect* W = look.at(t, 1.5, -1e9, 1e9); if (!W || W->pane) continue; const double foot = std::max(W->y0, 0.0), h = w > 1.5 ? 3.0 : 2.5; if (foot > .8) continue; bool ok = true;
      for (int i = 0; i <= 6 && ok; i++) for (int k = 0; k <= 7 && ok; k++) { const Rect* q = look.at(t + (i / 6.0 - .5) * (w + 2 * SIDE), foot + .05 + k / 7.0 * (h + HEAD - .05), -1e9, 1e9); ok = q && !q->pane && std::fabs(q->d - W->d) < .03; } if (!ok) continue;
      const double d = W->d + .02; const double* c = paint(t, d); Rect r{t - w / 2, t + w / 2, foot, foot + h, d, {c[0], c[1], c[2], PLANKS}, false, {0, 0, 0, 0}}; auto P = [&](double a, double y) { return V3{f.nx * d + f.nz * a, y, f.nz * d - f.nx * a}; };
      mb.quad({P(r.t0, r.y0), P(r.t1, r.y0), P(r.t1, r.y1), P(r.t0, r.y1)}, {f.nx, 0, f.nz}, {V2{U, 0}, V2{U + 1, 0}, V2{U + 1, 1}, V2{U, 1}}, {c[0], c[1], c[2]}, PLANKS); round(f, look, r); f.r.push_back(r); n.given++; off = 1e9; break; }
  }
}
inline Count lay(MeshBuilder& mb, const Style& s) {
  Count n; std::map<int, Face> F = faces(mb); doors(mb, F, s, n); if (s.window < 0 && !s.strings && !s.dentils && !s.pipes) return n; double base = 1e18; for (const auto& [k, f] : F) for (const Rect& q : f.r) base = std::min(base, q.y0);
  for (const auto& [key_, f] : F) {
    const Look look(f); std::map<int, std::vector<std::pair<double, double>>> rows;   // pane rows by the wall's depth, dm: sill, head
    double wide = 0; for (const Rect& r : f.r) wide = std::max(wide, r.t1 - r.t0);
    for (const Rect& p0 : f.r) {
      Rect p = p0; if (p.pane) for (const Rect& q : f.r) if (q.pane && std::fabs(q.y0 - p.y1) < 0.03 && q.t0 > p.t0 - 0.01 && q.t1 < p.t1 + 0.01 && q.y1 - q.y0 < 0.7 && std::fabs(q.d - p.d) < 0.03) p.y1 = q.y1;   // a head in steps
      const double w = p.t1 - p.t0, h = p.y1 - p.y0; if (!p.pane || w < 0.45 || w > 2.8 || h < 0.7 || h > 5) continue; n.panes++; const double c = (p.t0 + p.t1) / 2, m = (p.y0 + p.y1) / 2;
      const Rect* g = look.at(p.t0 - 0.12, m, p.d - 0.3, p.d + 0.3); const Rect* g2 = look.at(p.t1 + 0.12, m, p.d - 0.3, p.d + 0.3); if ((g && g->pane) || (g2 && g2->pane)) { n.nowall++; continue; }   // a glass wall
      const double pts[6][2] = {{p.t0 - SIDE * .7, m}, {p.t1 + SIDE * .7, m}, {c, p.y1 + HEAD * .7}, {c, p.y0 - FOOT * .7}, {p.t0 - SIDE * .7, p.y1 + HEAD * .7}, {p.t1 + SIDE * .7, p.y0 - FOOT * .7}}; const Rect* W = nullptr; int on = 0, pre = 0;
      for (const auto& q : pts) { const Rect* r = look.at(q[0], q[1], p.d - 0.6, p.d + 0.6); if (!r || r->pane) continue; if (!W) W = r; if (std::fabs(r->d - W->d) < 0.02) on++; else pre++; }
      for (double e : {0.06, 0.14}) for (const auto& q : {std::pair<double, double>{p.t0 - e, m}, {p.t1 + e, m}, {c, p.y1 + e}, {c, p.y0 - e}}) if (const Rect* r = look.at(q.first, q.second, p.d - 0.6, p.d + 0.6)) if (W && !r->pane && std::fabs(r->d - W->d) > 0.015) pre++;
      if (!W || on < 5) { if (pre) n.own++; else n.nowall++; continue; } rows[(int)std::lround(W->d * 10)].push_back({p.y0, p.y1});
      if (s.sashes) for (uint32_t k : p.v) if (double& u = mb.uvs[k * 2]; u >= -0.01 && u <= 1.01) u += 60;   // a window in a mason's wall, not tower glass: the shader gives it sashes and bars (lmGlass `house`)
      if (pre > 1) { n.own++; continue; } if (s.window < 0 || p.y0 > base + RELIEF_TOP) continue; n.framed++;
      const double t0 = p.t0 - SIDE, t1 = p.t1 + SIDE, y0 = p.y0 - FOOT, y1 = p.y1 + HEAD, W_ = t1 - t0, H_ = y1 - y0; const int kind = s.window == MOULDED && w > 0.9 && h > 1.7 && p.y0 < 1e9 ? MOULDED : s.window;
      if (p.d > W->d + RELIEF_OUT + 0.006) { carrier(mb, f, *W, kind, t0, t1, y0, y1); continue; }
      const double a = SIDE / W_, b = 1 - a, lo = FOOT / H_, hi = 1 - HEAD / H_;   // the pane lies back: four strips round the hole
      carrier(mb, f, *W, kind, t0, t1, y0, p.y0, 0, 1, 0, lo); carrier(mb, f, *W, kind, t0, t1, p.y1, y1, 0, 1, hi, 1); carrier(mb, f, *W, kind, t0, p.t0, p.y0, p.y1, 0, a, lo, hi); carrier(mb, f, *W, kind, p.t1, t1, p.y0, p.y1, b, 1, lo, hi);
    }
    // the walls with windows in them: the storeys of each, then its strips
    for (auto& [dm, R] : rows) {
      std::sort(R.begin(), R.end()); std::vector<std::pair<double, double>> st; for (auto& q : R) { if (st.empty() || q.first > st.back().first + 1.6) st.push_back(q); else st.back().second = std::max(st.back().second, q.second); }
      double t0 = 1e18, t1 = -1e18, y0 = 1e18, y1 = -1e18, D = 0; for (const Rect& r : f.r) if (!r.pane && std::fabs(r.d - dm / 10.0) < 0.06 && r.t1 - r.t0 > 0.5) { t0 = std::min(t0, r.t0); t1 = std::max(t1, r.t1); y0 = std::min(y0, r.y0); y1 = std::max(y1, r.y1); D = r.d; } if (t1 - t0 < RELIEF_STRING_LEAST) continue;
      auto strip = [&](int kind, double ya, double yb) {   // along the wall where it is bare: runs of whole half metres
        long laid = 0; double from = 1e18; const Rect* W = nullptr; const int N = std::max(1, (int)std::floor((t1 - t0) / 0.5)); const double step = (t1 - t0) / N;
        for (int i = 0; i <= N; i++) { const double t = t0 + (i + 0.5) * step; const Rect* r = nullptr; bool ok = i < N; if (ok) for (double y : {ya + 0.03, (ya + yb) / 2, yb - 0.03}) { const Rect* q = look.at(t, y, D - 0.03, D + 1.5); if (!q || q->pane || std::fabs(q->d - D) > 0.03) { ok = false; break; } r = q; }
          if (ok && from > 1e17) { from = t0 + i * step; W = r; } if (!ok && from < 1e17) { const double to = t0 + i * step; if (to - from > 1.0) { carrier(mb, f, *W, kind, from, to, ya, yb); laid++; } from = 1e18; } } return laid; };
      if (s.strings) for (size_t k = 1; k < st.size(); k++) { const double gap = st[k].first - st[k - 1].second; if (gap < HEAD + FOOT + STRING_H + 0.02) continue; const double y = std::min(st[k].first - FOOT - STRING_H - 0.01, st[k - 1].second + HEAD + 0.7 * (gap - HEAD - FOOT - STRING_H)); n.strings += strip(STRING, y, y + STRING_H); if (s.strings < 2) break; }
      if (s.dentils && y1 - st.back().second > HEAD + DENTIL_H + 0.02) n.dentils += strip(DENTILS, y1 - DENTIL_H, y1);
      if (s.pipes && t1 - t0 > 6 && y1 - y0 > 5) for (double t = t0 + 0.45; t < t1 - 0.3; t += RELIEF_PIPE_EVERY) {   // beside the corner, from the eaves as far down as the wall is bare
        double top = 0, low = 0; const Rect* W = nullptr; for (double y = y1 - 0.15; y > y0; y -= 0.4) { bool ok = true; for (double e : {-0.12, 0.0, 0.12}) { const Rect* q = look.at(t + e, y, D - 0.03, D + 0.6); ok = ok && q && !q->pane && std::fabs(q->d - D) < 0.03; if (ok) W = W ? W : q; } if (!ok) { if (W && top > 0) break; continue; } if (top == 0) top = y + 0.15; low = y; }
        if (W && low - y0 < 0.5) low = y0; if (W && top - low > 4) { carrier(mb, f, *W, PIPE, t - PIPE_W / 2, t + PIPE_W / 2, low, top); n.pipes++; } }
    }
  }
  return n;
}
}  // namespace wallwork

/** the numbers per building; the ones not named here go by the rule of reliefOf() */
inline const std::unordered_map<std::string, wallwork::Style>& reliefTable() {
  using namespace wallwork; static const Style NONE{-1, 0, false, false};
  static const std::unordered_map<std::string, Style> T = [] {
    std::unordered_map<std::string, Style> t;
    // carved by their own builders, or nothing for a mason: left alone
    for (const char* n : {"spreckelsTempleOfMusic", "hotelDeVille", "sacreCoeurFull", "notreDameFull", "cityHall", "palaceOfFineArts_3301_lyon", "palacePeristyle", "palaceHall", "pantheonFull", "eiffelTower", "sainteChapelle", "invalides", "saintSulpice", "operaGarnierFull", "centrePompidou", "fondationLouisVuitton", "sutroTowerNear", "goldenGateBridgeNear", "bayBridgeNear"}) t[n] = NONE;
    // great stone fronts: an order of storeys, dentils under the eaves
    for (const char* n : {"placeVendome", "gabrielPalaces", "hotelSaintFlorentin", "beauxArts", "legionHonneur", "institutWings", "ecoleDeDroit", "palaisAlma", "prefecturePolice", "palaisJusticeMai", "grandHotel"}) t[n] = {MOULDED, 2, true, false};
    t["hotelDeCluny"] = t["conciergerie"] = {-1, 1, false, true};
    return t;
  }();
  return T;
}
/** by rule: a stone or plaster house of the old kind has moulded windows, brick has stone lintels and sills, concrete a plain sill, glass and metal nothing */
inline wallwork::Style reliefOf(const std::string& proc, const MeshBuilder& mb) {
  using namespace wallwork; const auto it = reliefTable().find(proc); if (it != reliefTable().end()) return it->second;
  double A[32] = {0}, pale = 0, red = 0; for (size_t i = 0; i + 2 < mb.indices.size(); i += 3) { const uint32_t* v = &mb.indices[i]; if (std::fabs(mb.normals[v[0] * 3 + 1]) > 0.1) continue; const double *a = &mb.positions[v[0] * 3], *b = &mb.positions[v[1] * 3], *c = &mb.positions[v[2] * 3], *k = &mb.colors[v[0] * 4];
    const double ar = 0.5 * std::fabs(std::hypot((b[0] - a[0]) * (c[1] - a[1]) - (b[1] - a[1]) * (c[0] - a[0]), (b[2] - a[2]) * (c[1] - a[1]) - (b[1] - a[1]) * (c[2] - a[2]))); const int s = k[3] > 0.5 ? 31 : (int)(k[3] * 64 + 0.5); if (paneColour(k[0], k[1], k[2], k[3])) { A[6] += ar; continue; } A[s] += ar; if (s == 0) (k[0] > 1.5 * k[2] && k[1] < 0.74 * k[0] ? red : pale) += ar; }
  A[1] += pale; A[2] += red; int m = 1; for (int s = 1; s < 31; s++) if (A[s] > A[m]) m = s;
  if (m == 1 || m == 8) return {MOULDED, 1, m == 1, true}; if (m == 2) return {PLAIN, 1, false, true}; if (m == 5 || m == 4 || m == 3) return {PLAIN, 0, false, true, false}; return {-1, 0, false, false};
}
/** lays the carriers; called after finishLandmark() */
inline wallwork::Count reliefLandmark(const std::string& proc, MeshBuilder& mb) {
  static const bool off = std::getenv("GP_NORELIEF") != nullptr; if (off || mb.indices.size() > 720000) return {};
  const wallwork::Style s = reliefOf(proc, mb);   return wallwork::lay(mb, s);
}
}  // namespace geo
