// city_bridges.hpp — BUILDSTEPS-MAP job J9: render/bridges.ts (deck, railDeck, parisViaduct, metroViaduct, archSpans, ...) and City.buildSteps S15
// (city.ts:6239-6403: bridge / ramp / viaduct decks, lid roads, rail decks). Line-by-line; yields dropped. Meshes `lidroad:<surface>:k` (road group) and
// `decks:k` (building group, cartoonDeck). Golden: tests/city_bridges_test.cpp (config only-bridges).
// TODO (J10, landmark covers): `coveredDecks`/`outsideCovers` (always empty without landmarks), `deckWalk` (filled by coverEdges).
#pragma once
#include "tune.hpp"
#include <cmath>
#include <functional>
#include "city_roads.hpp"
#include "landmarks/models.hpp"

namespace geo {
namespace br {

TUNE(double, FIXED_, 0);
inline const Rgb ASPHALT{0.2, 0.2, 0.21};
inline const Rgb PAVING_DEFAULT{0.6, 0.58, 0.54};
inline const Rgb STONE_DEFAULT{0.72, 0.68, 0.6};
struct DeckTones { Rgb paving, stone; };  // bridges.ts:33
inline const DeckTones PARIS_DECK{{0.312, 0.312, 0.29}, {0.42, 0.4, 0.36}};
inline const Rgb UNDER{0.36, 0.35, 0.33};

struct Frame { double x, z, y, nx, nz, s; };

TUNE(double, LAND_END_DY, 0.4); TUNE(double, LAND_END_SINK, 0.3);
TUNE(bool, DECK_TRIM_ENDS_ONLY, true);
// (port) raised roads this wide get a road surface and lines; DECK_LANES_WIDE and up, a lane line each side of the middle one
TUNE(bool, DECK_WEDGES, true); TUNE(double, DECK_WEDGE_TURN, 110); TUNE(double, DECK_WEDGE_DROP, 0.002); TUNE(double, DECK_WEDGE_STEP, 0.02); TUNE(bool, DECK_ROADS, true); TUNE(double, DECK_ROAD_WIDE, 5.4); TUNE(double, DECK_LANES_WIDE, 11.0); TUNE(double, DECK_ROAD_LIFT, 0.025); TUNE(double, DECK_MARK_LIFT, 0.045); TUNE(bool, DECK_ROAD_EXACT, true);
TUNE(double, EMBANKMENT, 3.5);
TUNE(double, WALK_POST_EVERY, 1.5); TUNE(double, WALK_GLAZED_H, 2.6);
inline const Rgb WALK_GLASS{0.55, 0.68, 0.72};
inline const Rgb WALK_IRON{0.17, 0.2, 0.19};
constexpr double FOOT_SLAB_CLEAR = 1.2, FOOT_PIER_EVERY = 10;
TUNE(bool, PLAIN_FOOT_RAILING, true); constexpr double FOOT_FASCIA = 0.45;
inline const Rgb FOOT_EDGE{0.3, 0.31, 0.3};
TUNE(double, RAIL_BANK_SLOPE, 1.5); TUNE(double, RAIL_BANK_MAX, 9);
inline const Rgb TURF{0.2, 0.29, 0.15};

// /Petite Ceinture|^Ligne d[e'’]|Raccordement|Coulée Verte/
inline bool RAIL_WALK(const std::string& n) {
  if (n.find("Petite Ceinture") != std::string::npos || n.find("Raccordement") != std::string::npos || n.find("Coul\xC3\xA9" "e Verte") != std::string::npos) return true;
  if (n.compare(0, 7, "Ligne d") == 0 && n.size() > 7) {
    if (n[7] == 'e' || n[7] == '\'') return true;
    if (n.compare(7, 3, "\xE2\x80\x99") == 0) return true;
  }
  return false;
}

using Quad = std::array<V3, 4>;
using Under = std::function<bool(double, double, double, double)>;
using Pred3 = std::function<bool(double, double, double)>;
using Ground = std::function<double(double, double)>;

TUNE(bool, BANK_OPENS, true);
// bridges.ts:100 ... landEndFaces
inline void landEndFaces(MeshBuilder& out, const std::vector<Frame>& f, double outer, double top, const Ground& ground, const Rgb& tint) {
  if (f.size() < 2) return;
  for (size_t ix : {size_t(0), f.size() - 1}) {
    const Frame& a = f[ix];
    if (std::fabs(ground(a.x, a.z) - a.y) > LAND_END_DY) continue;
    const P2 l{a.x - a.nx * outer, a.z - a.nz * outer}, r{a.x + a.nx * outer, a.z + a.nz * outer};
    const double bl = jsMin(ground(l.x, l.z), a.y) - LAND_END_SINK, brr = jsMin(ground(r.x, r.z), a.y) - LAND_END_SINK;
    const V3 n = ix == 0 ? V3{a.nz, 0, -a.nx} : V3{-a.nz, 0, a.nx};
    out.quad({{{l.x, bl, l.z}, {r.x, brr, r.z}, {r.x, a.y + top, r.z}, {l.x, a.y + top, l.z}}}, n, UVQ, tint, FIXED_);
  }
}

// bridges.ts:130
inline std::vector<Frame> frames(const std::vector<XZ>& pts, const std::vector<double>& hs) {
  std::vector<Frame> out;
  double s = 0;
  for (size_t i = 0; i < pts.size(); i++) {
    if (i > 0) s += jsHypot({pts[i].x - pts[i - 1].x, pts[i].z - pts[i - 1].z});
    const XZ a = pts[i == 0 ? 0 : i - 1];
    const XZ b = pts[std::min(pts.size() - 1, i + 1)];
    double dx = b.x - a.x, dz = b.z - a.z;
    const double len = jsOr1(jsHypot({dx, dz}));
    dx /= len; dz /= len;
    out.push_back({pts[i].x, pts[i].z, hs[i], dz, -dx, s});
  }
  return out;
}

// bridges.ts:149
inline void strip(MeshBuilder& out, const std::vector<Frame>& f, double o0, double o1, double dy, const Rgb& tint, bool down = false) {
  for (size_t i = 1; i < f.size(); i++) {
    const Frame &p = f[i - 1], &q = f[i];
    auto c = [&](const Frame& fr, double o) { return V3{fr.x + fr.nx * o, fr.y + dy, fr.z + fr.nz * o}; };
    Quad quad = {{c(p, o0), c(p, o1), c(q, o1), c(q, o0)}};
    if (down) std::reverse(quad.begin(), quad.end());
    out.quad(quad, {0, down ? -1.0 : 1.0, 0}, UVQ, tint, FIXED_);
  }
}

// (port) What carries a slab, seen from below: beams along it and one across every BEAM_CROSS metres. dy: the slab's underside.
TUNE(bool, BEAMS, true); TUNE(double, BEAM_EVERY, 2.3); TUNE(double, BEAM_DEEP, 0.42); TUNE(double, BEAM_WIDE, 0.36); TUNE(double, BEAM_CROSS, 7.0); TUNE(double, BEAM_CROSS_DEEP, 0.3);
inline void beams(MeshBuilder& out, const std::vector<Frame>& f, double o0, double o1, double dy, const Rgb& tint, double wide = 0, double every = 0, double cross = 0) {
  if (!BEAMS || f.size() < 2 || o1 - o0 < 2) return; const double w = (wide > 0 ? wide : BEAM_WIDE) / 2, in = 0.35 + w; const int n = std::max(2, (int)std::lround((o1 - o0 - 2 * in) / (every > 0 ? every : BEAM_EVERY)) + 1); const Rgb side{tint[0] * 1.06, tint[1] * 1.06, tint[2] * 1.06}; const auto at = [&](const Frame& r, double o, double y) { return V3{r.x + r.nx * o, r.y + y, r.z + r.nz * o}; };
  for (int k = 0; k < n; k++) { const double o = o0 + in + (o1 - o0 - 2 * in) * k / (n - 1); strip(out, f, o - w, o + w, dy - BEAM_DEEP, tint, true);
    for (size_t i = 1; i < f.size(); i++) for (int s : {-1, 1}) { const Frame &p = f[i - 1], &q = f[i]; Quad u = {{at(p, o + s * w, dy - BEAM_DEEP), at(q, o + s * w, dy - BEAM_DEEP), at(q, o + s * w, dy + .02), at(p, o + s * w, dy + .02)}}; if (s < 0) std::reverse(u.begin(), u.end()); out.quad(u, {p.nx * s, 0, p.nz * s}, UVQ, side, FIXED_); } }
  const double C = cross > 0 ? cross : BEAM_CROSS; for (double s = C / 2; s < f.back().s; s += C) { size_t i = 1; while (i + 1 < f.size() && f[i].s < s) i++; const Frame &a = f[i - 1], &b = f[i]; const double t = b.s > a.s ? std::clamp((s - a.s) / (b.s - a.s), 0., 1.) : 0, dx = b.x - a.x, dz = b.z - a.z, l = std::max(1e-6, std::hypot(dx, dz)), hx = dx / l * w * .8, hz = dz / l * w * .8; const Frame m{a.x + dx * t, a.z + dz * t, a.y + (b.y - a.y) * t, a.nx, a.nz, s}; const double y = dy - BEAM_CROSS_DEEP;
    const auto g = [&](double o, double e, double h) { V3 v = at(m, o, h); v[0] += hx * e; v[2] += hz * e; return v; };
    out.quad({{g(o0 + .1, -1, y), g(o0 + .1, 1, y), g(o1 - .1, 1, y), g(o1 - .1, -1, y)}}, {0, -1, 0}, UVQ, tint, FIXED_); for (int e : {-1, 1}) { Quad u = {{g(o0 + .1, e, y), g(o1 - .1, e, y), g(o1 - .1, e, dy + .02), g(o0 + .1, e, dy + .02)}}; if (e > 0) std::reverse(u.begin(), u.end()); out.quad(u, {dx / l * e, 0, dz / l * e}, UVQ, side, FIXED_); } }
}

// bridges.ts:162
inline void wall(MeshBuilder& out, const std::vector<Frame>& f, double o, double dy0, double dy1, const Rgb& tint, int facing, const Ground& ground = nullptr) {
  for (size_t i = 1; i < f.size(); i++) {
    const Frame &p = f[i - 1], &q = f[i];
    auto at = [&](const Frame& fr, double dy, bool toGround) {
      const double x = fr.x + fr.nx * o, z = fr.z + fr.nz * o;
      return V3{x, toGround && ground ? jsMin(ground(x, z) - 0.3, fr.y + dy1) : fr.y + dy, z};
    };
    const bool lo = (bool)ground;
    Quad quad = {{at(p, dy0, lo), at(q, dy0, lo), at(q, dy1, false), at(p, dy1, false)}};
    if (facing < 0) std::reverse(quad.begin(), quad.end());
    out.quad(quad, {p.nx * facing, 0, p.nz * facing}, UVQ, tint, FIXED_);
  }
}

// bridges.ts:186
inline void bank(MeshBuilder& out, const std::vector<Frame>& f, double o, double top, int side, const Ground& ground, double slope = 2) {
  struct TF { V3 top, foot; };
  auto at = [&](const Frame& fr) {
    const double x = fr.x + fr.nx * o, z = fr.z + fr.nz * o;
    const double run = jsMax(0.5, slope * (fr.y + top - ground(x, z)));
    const double fx = x + fr.nx * side * run, fz = z + fr.nz * side * run;
    return TF{{x, fr.y + top, z}, {fx, ground(fx, fz) - 0.15, fz}};
  };
  for (size_t i = 1; i < f.size(); i++) {
    const TF p = at(f[i - 1]), q = at(f[i]);
    const V3 n{f[i - 1].nx * side * 0.45, 0.9, f[i - 1].nz * side * 0.45};
    Quad quad = {{p.foot, q.foot, q.top, p.top}};
    Quad rev = quad; std::reverse(rev.begin(), rev.end());
    out.quad(side > 0 ? quad : rev, n, UVQ, TURF, FIXED_);
    out.quad(side > 0 ? rev : quad, n, UVQ, TURF, FIXED_);
  }
}

inline bool FREEWAY(const std::string& k) { return k == "motorway" || k == "motorway_link"; }

inline bool standsClear(const std::vector<Frame>& f, const Ground& ground, double clear = EMBANKMENT) {
  for (const Frame& fr : f) if (fr.y - ground(fr.x, fr.z) > clear) return true;
  return false;
}

// bridges.ts:... frameAt
inline Frame frameAt(const std::vector<Frame>& f, double s) {
  size_t k = 1;
  while (k < f.size() - 1 && f[k].s < s) k++;
  const Frame &p = f[k - 1], &q = f[k];
  const double t = jsMax(0, jsMin(1, (s - p.s) / jsMax(1e-6, q.s - p.s)));
  return {p.x + (q.x - p.x) * t, p.z + (q.z - p.z) * t, p.y + (q.y - p.y) * t, p.nx, p.nz, s};
}

inline std::vector<std::vector<Frame>> sampledRuns(const std::vector<Frame>& f, const std::function<bool(const Frame&)>& open) {
  const double total = f.back().s;
  std::vector<std::vector<Frame>> runs;
  std::vector<Frame> cur;
  const double n = jsMax(1, std::ceil(total / 2));
  for (double i = 0; i <= n; i++) {
    const Frame fr = frameAt(f, (total * i) / n);
    if (open(fr)) cur.push_back(fr);
    else { if (cur.size() >= 2) runs.push_back(cur); cur.clear(); }
  }
  if (cur.size() >= 2) runs.push_back(cur);
  return runs;
}

inline std::vector<std::vector<Frame>> endRuns(const std::vector<Frame>& f, const std::function<bool(const Frame&)>& open) {
  const double total = f.back().s;
  const double n = jsMax(1, std::ceil(total / 2));
  std::vector<Frame> all;
  for (double i = 0; i <= n; i++) all.push_back(frameAt(f, (total * i) / n));
  int a = 0, b = (int)all.size() - 1;
  while (a <= b && !open(all[a])) a++;
  while (b >= a && !open(all[b])) b--;
  if (b - a >= 1) return {std::vector<Frame>(all.begin() + a, all.begin() + b + 1)};
  return {};
}

inline std::vector<std::vector<Frame>> openRuns(const std::vector<Frame>& f, double offset, const Pred3& beside) {
  if (!beside) return {f};
  return sampledRuns(f, [&](const Frame& fr) { return !beside(fr.x + fr.nx * offset, fr.z + fr.nz * offset, fr.y); });
}

// bridges.ts:~410 An upright box rotated to `heading`
inline void pier(MeshBuilder& out, double x, double z, double y0, double y1, double hx, double hz, double heading, const Rgb& tint = UNDER) {
  MeshBuilder tmp;
  box(tmp, 0, (y0 + y1) / 2, 0, hx, (y1 - y0) / 2, hz, tint, FIXED_);
  const double c = std::cos(heading), s = std::sin(heading);
  const uint32_t base = (uint32_t)(out.positions.size() / 3);
  for (size_t i = 0; i < tmp.positions.size(); i += 3) {
    const double px = tmp.positions[i], pz = tmp.positions[i + 2];
    out.positions.insert(out.positions.end(), {x + px * c + pz * s, tmp.positions[i + 1], z - px * s + pz * c});
    const double nx = tmp.normals[i], nz = tmp.normals[i + 2];
    out.normals.insert(out.normals.end(), {nx * c + nz * s, tmp.normals[i + 1], -nx * s + nz * c});
  }
  out.uvs.insert(out.uvs.end(), tmp.uvs.begin(), tmp.uvs.end());
  out.colors.insert(out.colors.end(), tmp.colors.begin(), tmp.colors.end());
  for (uint32_t idx : tmp.indices) out.indices.push_back(base + idx);
}

struct BridgeStyle { bool steel; int arches; double rise; bool niches; Rgb colour; };  // bridges.ts:... BridgeStyle
inline const BridgeStyle* bridgeStyle(const std::string& n) {
  static const BridgeStyle marie{false, 5, 0.85, true, {0.78, 0.73, 0.63}}, lp{false, 3, 0.55, false, {0.8, 0.76, 0.67}}, sl{true, 1, 1, false, {0.24, 0.29, 0.28}};
  if (n == "Pont Marie") return &marie;
  if (n == "Pont Louis-Philippe") return &lp;
  if (n == "Pont Saint-Louis") return &sl;
  return nullptr;
}

inline void ribSeg(MeshBuilder& out, const V3& a, const V3& b, double r, const Rgb& c) {
  const double dx = b[0] - a[0], dz = b[2] - a[2];
  const double l = jsOr1(jsHypot({dx, dz}));
  const double sx = (-dz / l) * r, sz = (dx / l) * r;
  auto v = [&](const V3& p, double u, double w) { return V3{p[0] + sx * u, p[1] + w * r, p[2] + sz * u}; };
  struct Fc { double u0, w0, u1, w1; V3 n; };
  const Fc faces[4] = {{-1, 1, 1, 1, {0, 1, 0}}, {1, -1, -1, -1, {0, -1, 0}}, {-1, -1, -1, 1, {-sx / r, 0, -sz / r}}, {1, 1, 1, -1, {sx / r, 0, sz / r}}};
  for (const Fc& fc : faces) out.quad({{v(a, fc.u0, fc.w0), v(b, fc.u0, fc.w0), v(b, fc.u1, fc.w1), v(a, fc.u1, fc.w1)}}, fc.n, UVQ, c, FIXED_);
}

// bridges.ts:~490 archSpans
inline void archSpans(MeshBuilder& out, const std::vector<Frame>& f, const BridgeStyle& st, double half, double top, const Ground& ground) {
  const double L = f.back().s;
  if (L < 10) return;
  double low = INFINITY;
  for (double s = 0; s <= L; s += 2) { const Frame fr = frameAt(f, s); low = jsMin(low, ground(fr.x, fr.z)); }
  auto at = [&](double s, double o, double y) { const Frame fr = frameAt(f, s); return V3{fr.x + fr.nx * o, y, fr.z + fr.nz * o}; };
  auto deckY = [&](double s) { return frameAt(f, s).y + top; };
  if (st.steel) {
    const Rgb& c = st.colour;
    double deckMin = INFINITY;
    for (double s = 0; s <= L; s += 2) deckMin = jsMin(deckMin, deckY(s));
    const double spring = jsMax(low + 0.8, deckMin - 4);
    for (int side : {-1, 1}) {
      const double o = side * half;
      for (double s = 0; s < L - 1e-6; s += 1.5) {
        const double s1 = jsMin(L, s + 1.5);
        out.quad({{at(s, o, deckY(s) - 0.9), at(s1, o, deckY(s1) - 0.9), at(s1, o, deckY(s1) - 0.05), at(s, o, deckY(s) - 0.05)}}, {0, 0, 1}, UVQ, c, FIXED_);
      }
    }
    for (int side : {-1, 1}) {
      const double o = side * (half - 0.4);
      bool havePrev = false; V3 prev{};
      for (double s = 0; s <= L + 1e-6; s += L / 24) {
        const double d = deckY(s) - 0.9;
        const double y = spring + (d - spring) * std::sin((M_PI * s) / L);
        const V3 p = at(s, o, y);
        if (havePrev) ribSeg(out, prev, p, 0.4, c);
        if (havePrev && std::fmod(jsRound(s / (L / 24)), 2) == 0 && d - y > 0.4) ribSeg(out, p, at(s, o, d), 0.08, c);
        prev = p; havePrev = true;
      }
    }
    return;
  }
  const int n = st.arches;
  const double abut = jsMin(8, L * 0.08);
  const double pierW = jsMax(2.5, (L - 2 * abut) * 0.08);
  const double span = (L - 2 * abut - (n - 1) * pierW) / n;
  if (span < 3) return;
  const double r = span / 2;
  double minDeck = INFINITY;
  for (int i = 0; i < 20; i++) minDeck = jsMin(minDeck, deckY(abut + ((L - 2 * abut) * i) / 19));
  const double spring = jsMax(low + 0.5, jsMin(low + 2.5, minDeck - 1.2 - r * st.rise));
  auto arch = [&](int k) { const double a = abut + k * (span + pierW); return std::pair<double, double>{a, a + span}; };
  std::vector<double> riseOf;
  for (int k = 0; k < n; k++) {
    const auto [a, b] = arch(k);
    double dm = INFINITY;
    for (int q = 0; q <= 12; q++) dm = jsMin(dm, deckY(a + ((b - a) * q) / 12));
    riseOf.push_back(jsMax(0.8, jsMin(r * st.rise, dm - 1.1 - spring)));
  }
  auto under = [&](double s) {
    for (int k = 0; k < n; k++) {
      const auto [a, b] = arch(k);
      if (s > a && s < b) {
        const double u = (s - (a + b) / 2) / r;
        return jsMin(deckY(s) - 0.6, spring + riseOf[k] * std::sqrt(jsMax(0, 1 - u * u)));
      }
    }
    return low - 0.5;
  };
  const Rgb stone = st.colour;
  const Rgb ring{jsMin(1, stone[0] * 1.08), jsMin(1, stone[1] * 1.08), jsMin(1, stone[2] * 1.08)};
  const double step = 0.6;
  for (int side : {-1, 1}) {
    const double o = side * half;
    for (double s = 0; s < L - 1e-6; s += step) {
      const double s1 = jsMin(L, s + step);
      Quad q = {{at(s, o, under(s)), at(s1, o, under(s1)), at(s1, o, deckY(s1)), at(s, o, deckY(s))}};
      if (side < 0) std::reverse(q.begin(), q.end());
      const Frame fr = frameAt(f, s);
      out.quad(q, {fr.nx * side, 0, fr.nz * side}, UVQ, stone, FIXED_);
      if (under(s) > low && under(s1) > low) {
        const double b0 = under(s), b1 = under(s1);
        Quad rq = {{at(s, o + side * 0.06, b0), at(s1, o + side * 0.06, b1), at(s1, o + side * 0.06, b1 + 0.7), at(s, o + side * 0.06, b0 + 0.7)}};
        if (side < 0) std::reverse(rq.begin(), rq.end());
        out.quad(rq, {fr.nx * side, 0, fr.nz * side}, UVQ, ring, FIXED_);
      }
    }
  }
  for (int k = 0; k < n; k++) {
    const auto [a, b] = arch(k);
    for (double s = a; s < b - 1e-6; s += step / 2) {
      const double s1 = jsMin(b, s + step / 2);
      out.quad({{at(s, -half, under(s)), at(s1, -half, under(s1)), at(s1, half, under(s1)), at(s, half, under(s))}}, {0, -1, 0}, UVQ, {stone[0] * 0.55, stone[1] * 0.55, stone[2] * 0.55}, FIXED_);
    }
  }
  for (int k = 0; k < n - 1; k++) {
    const double mid = arch(k).second + pierW / 2;
    for (int side : {-1, 1}) {
      const V3 tip = at(mid, side * (half + pierW * 0.9), 0);
      const V3 l = at(mid - pierW / 2, side * half, 0);
      const V3 rr = at(mid + pierW / 2, side * half, 0);
      const double y0 = low - 0.5, y1 = spring + 0.4;
      const std::pair<V3, V3> prs[2] = {{l, tip}, {tip, rr}};
      for (const auto& [p, q] : prs) {
        Quad quad = {{{p[0], y0, p[2]}, {q[0], y0, q[2]}, {q[0], y1, q[2]}, {p[0], y1, p[2]}}};
        const double nx = q[2] - p[2], nz = -(q[0] - p[0]);
        if (side < 0) std::reverse(quad.begin(), quad.end());
        out.quad(quad, {nx * side, 0, nz * side}, UVQ, stone, FIXED_);
      }
      const V3 apex{(l[0] + rr[0]) / 2, y1 + pierW * 0.6, (l[2] + rr[2]) / 2};
      const Rgb capC{stone[0] * 0.9, stone[1] * 0.9, stone[2] * 0.9};
      out.quad({{{l[0], y1, l[2]}, {tip[0], y1, tip[2]}, apex, apex}}, {0, 0.6, 0}, UVQ, capC, FIXED_);
      out.quad({{{tip[0], y1, tip[2]}, {rr[0], y1, rr[2]}, apex, apex}}, {0, 0.6, 0}, UVQ, capC, FIXED_);
      if (st.niches) {
        const Frame fr = frameAt(f, mid);
        const double o = side * (half + 0.04);
        const double w = pierW * 0.22;
        const double ny0 = y1 + pierW * 0.7;
        const double ny1 = jsMin(deckY(mid) - 1, ny0 + 2.6);
        if (ny1 - ny0 > 1) {
          Quad q = {{at(mid - w, o, ny0), at(mid + w, o, ny0), at(mid + w, o, ny1), at(mid - w, o, ny1)}};
          if (side < 0) std::reverse(q.begin(), q.end());
          out.quad(q, {fr.nx * side, 0, fr.nz * side}, UVQ, {0.32, 0.3, 0.27}, FIXED_);
        }
      }
    }
  }
}

}  // namespace br
}  // namespace geo
#include "foot_bridges.hpp"
namespace geo {
namespace br {
// bridges.ts:~205 One raised edge as a deck.
inline void deck(MeshBuilder& out, const PackedEdge& e, Terrain& terrain, std::optional<double> walk0, double drop, bool structured, bool hedged,
                 const Under& under, const Pred3& beside, const Pred3& onOther, const std::function<bool(double, double, double)>& overRail,
                 const DeckTones* tones, const Pred3& onGroundStreet,
                 const std::function<bool(const PackedEdge&, const std::vector<Frame>&)>& carriage = {}) {
  const Rgb PAVING = tones ? tones->paving : PAVING_DEFAULT;
  const Rgb STONE = tones ? tones->stone : STONE_DEFAULT;
  double walk = walk0 ? *walk0 : e.walk;
  const std::vector<XZ> pts = unpackPoints(e.points);
  if (pts.size() < 2 || !e.heights) return;
  if (onGroundStreet) {
    const std::vector<Frame> whole = frames(pts, *e.heights);
    auto open = [&](const Frame& fr) { return !onGroundStreet(fr.x, fr.z, fr.y); };
    const auto runs = DECK_TRIM_ENDS_ONLY ? endRuns(whole, open) : sampledRuns(whole, open);
    const double total = whole.back().s;
    if (!(runs.size() == 1 && runs[0][0].s < 0.01 && runs[0].back().s > total - 0.01)) {
      for (const auto& run : runs) {
        if (run.back().s - run[0].s < 1) continue;
        PackedEdge e2 = e;
        e2.points.clear(); e2.heights = std::vector<double>();
        for (const Frame& q : run) { e2.points.push_back(q.x); e2.points.push_back(q.z); e2.heights->push_back(q.y); }
        deck(out, e2, terrain, walk, drop, structured, hedged, under, beside, onOther, overRail, tones, nullptr, carriage);
      }
      return;
    }
  }
  const std::vector<Frame> f = frames(pts, *e.heights);
  const double road = e.foot ? 0 : e.width / 2;
  if (FREEWAY(e.kind)) walk = 0;
  const double outer = e.foot ? e.width / 2 : e.width / 2 + jsMax(0.6, walk);
  const Ground ground = [&](double x, double z) { return terrain.heightAt(x, z); };
  bool railBank = false;
  if (road > 0) {
    if (!(carriage && carriage(e, f))) strip(out, f, -road, road, 0.02, ASPHALT);   // (port) a wide deck's roadway is drawn as a road
    for (int side : {-1, 1}) {
      const double mid = side * (road + outer) / 2;
      const double past = side * (outer + 2.5);
      std::vector<std::vector<Frame>> runs;
      if (onOther) runs = sampledRuns(f, [&](const Frame& fr) { return !onOther(fr.x + fr.nx * mid, fr.z + fr.nz * mid, fr.y) && !onOther(fr.x + fr.nx * past, fr.z + fr.nz * past, fr.y); });
      else runs = {f};
      for (const auto& run : runs) strip(out, run, side < 0 ? -outer : road, side < 0 ? -road : outer, 0.15, PAVING);
    }
    wall(out, f, -road, 0.02, 0.15, PAVING, 1);
    wall(out, f, road, 0.02, 0.15, PAVING, -1);
  } else if (footb::mine(e)) { footb::surface(out, f, outer, e.walkStyle, PAVING);   // (port)
  } else if (e.surface == "wood") {
    strip(out, f, -outer, outer, 0.05, {0.5, 0.47, 0.42});
    const double total = f.back().s;
    for (double s = 0.3; s < total - 0.05; s += 0.3) {
      const Frame a = frameAt(f, s), b = frameAt(f, s + 0.035);
      out.quad({{{a.x - a.nx * outer, a.y + 0.06, a.z - a.nz * outer}, {a.x + a.nx * outer, a.y + 0.06, a.z + a.nz * outer},
                 {b.x + b.nx * outer, b.y + 0.06, b.z + b.nz * outer}, {b.x - b.nx * outer, b.y + 0.06, b.z - b.nz * outer}}}, {0, 1, 0}, UVQ, {0.3, 0.26, 0.21}, FIXED_);
    }
  } else {
    strip(out, f, -outer, outer, 0.05, PAVING);
  }
  const double top = road > 0 ? 0.15 : 0.05;
  landEndFaces(out, f, outer, top, ground, PAVING);
  if (hedged) {
    const Rgb green{0.22, 0.36, 0.2}, dark{0.16, 0.28, 0.15};
    for (int side : {-1, 1}) {
      const double o0 = side * outer, o1 = side * (outer + 0.7);
      wall(out, f, o0, top, top + 0.85, green, side == -1 ? 1 : -1);
      wall(out, f, o1, top, top + 0.85, dark, side);
      strip(out, f, jsMin(o0, o1), jsMax(o0, o1), top + 0.85, green);
      const double total = f.back().s;
      for (double s = 2 + (side > 0 ? 1.5 : 0); s < total - 1; s += 4.5) {
        const Frame fr = frameAt(f, s);
        const double cx = fr.x + fr.nx * side * (outer + 0.35), cz = fr.z + fr.nz * side * (outer + 0.35);
        box(out, cx, fr.y + top + 1.3, cz, 0.45, 0.5, 0.45, dark, FIXED_);
      }
    }
  }
  if (structured) return;
  if (footb::mine(e)) { footb::build(out, e, f, outer, ground, under, beside); return; }
  const BridgeStyle* style = e.bridge && e.name && !e.name->empty() ? bridgeStyle(*e.name) : nullptr;
  if (style) {
    for (int side : {-1, 1}) {
      const double o0 = side * outer, o1 = side * (outer + 0.3);
      const Rgb parapet = style->steel ? style->colour : STONE;
      if (style->steel) {
        wall(out, f, o1, top + 0.95, top + 1.1, parapet, side);
        strip(out, f, jsMin(o0, o1), jsMax(o0, o1), top + 1.1, parapet);
      } else {
        wall(out, f, o0, top, top + 1.1, parapet, side == -1 ? 1 : -1);
        wall(out, f, o1, top, top + 1.1, parapet, side);
        strip(out, f, jsMin(o0, o1), jsMax(o0, o1), top + 1.1, parapet);
      }
    }
    archSpans(out, f, *style, outer + 0.3, top, [&](double x, double z) { return terrain.heightAt(x, z) - drop; });
  } else if (overRail && e.bridge && !e.foot) {
    const Rgb PLATE{0.27, 0.31, 0.3}, IRON{0.17, 0.2, 0.19};
    wall(out, f, -outer - 0.15, -1.25, top, PLATE, -1);
    wall(out, f, outer + 0.15, -1.25, top, PLATE, 1);
    strip(out, f, -outer - 0.15, outer + 0.15, -1.25, UNDER, true); beams(out, f, -outer - 0.15, outer + 0.15, -1.25, PLATE, 0.24, 1.8, 4);
    for (int side : {-1, 1}) {
      for (const auto& run : openRuns(f, side * (outer + 0.8), beside)) {
        const double o0 = side * outer, o1 = side * (outer + 0.08);
        wall(out, run, o1, top + 1.05, top + 1.15, IRON, side);
        wall(out, run, o0, top + 1.05, top + 1.15, IRON, side == -1 ? 1 : -1);
        strip(out, run, jsMin(o0, o1), jsMax(o0, o1), top + 1.15, IRON);
        wall(out, run, o1, top + 0.3, top + 0.38, IRON, side);
        const double total = run.back().s, first = run[0].s;
        for (double s = first; s <= total; s += 2) {
          const Frame fr = frameAt(run, s);
          pier(out, fr.x + fr.nx * side * (outer + 0.04), fr.z + fr.nz * side * (outer + 0.04), fr.y + top, fr.y + top + 1.05, 0.04, 0.04, 0);
        }
      }
    }
    const double total = f.back().s;
    for (double s = 9; s < total - 4; s += 18) {
      const Frame fr = frameAt(f, s);
      for (int side : {-1, 1}) {
        const double cx = fr.x + fr.nx * side * outer, cz = fr.z + fr.nz * side * outer;
        if (overRail(cx, cz, 1.7) || (under && under(cx, cz, 0.5, fr.y - 1.25))) continue;
        if (fr.y - 1.25 - ground(cx, cz) > 1) pier(out, cx, cz, ground(cx, cz) - 0.5, fr.y - 1.25, 0.22, 0.22, std::atan2(fr.nx, fr.nz));
      }
    }
  } else if (e.bridge || (!(railBank = e.foot && e.name && RAIL_WALK(*e.name) && !standsClear(f, ground, RAIL_BANK_MAX)) && standsClear(f, ground, e.foot ? FOOT_SLAB_CLEAR : EMBANKMENT))) {
    const bool plainFoot = PLAIN_FOOT_RAILING && e.foot && e.walkStyle.empty() && tones == &PARIS_DECK;
    if (plainFoot) {
      wall(out, f, -outer - 0.12, -FOOT_FASCIA, top, FOOT_EDGE, -1);
      wall(out, f, outer + 0.12, -FOOT_FASCIA, top, FOOT_EDGE, 1);
      strip(out, f, -outer - 0.12, outer + 0.12, -FOOT_FASCIA, UNDER, true);
    } else {
      wall(out, f, -outer - 0.3, -0.9, top, STONE, -1);
      wall(out, f, outer + 0.3, -0.9, top, STONE, 1);
      strip(out, f, -outer - 0.3, outer + 0.3, -0.9, UNDER, true); beams(out, f, -outer - 0.3, outer + 0.3, -0.9, UNDER);
    }
    for (int side : {-1, 1}) {
      const double o0 = side * outer, o1 = side * (outer + 0.3);
      for (const auto& run : openRuns(f, side * (outer + 0.8), beside)) {
        if (e.walkStyle == "steel" || e.walkStyle == "timber" || plainFoot) {
          const double r1 = side * (outer + 0.06);
          wall(out, run, r1, top + 1.02, top + 1.1, WALK_IRON, side);
          wall(out, run, o0, top + 1.02, top + 1.1, WALK_IRON, side == -1 ? 1 : -1);
          wall(out, run, r1, top + 0.45, top + 0.5, WALK_IRON, side);
          const double len = run.back().s;
          for (double s0 = run[0].s; s0 <= len; s0 += WALK_POST_EVERY) {
            const Frame fr = frameAt(run, s0);
            pier(out, fr.x + fr.nx * side * (outer + 0.03), fr.z + fr.nz * side * (outer + 0.03), fr.y + top, fr.y + top + 1.1, 0.04, 0.04, 0);
          }
        } else if (e.walkStyle == "glazed") {
          wall(out, run, o0, top, top + WALK_GLAZED_H, WALK_GLASS, side == -1 ? 1 : -1);
          wall(out, run, o0, top, top + WALK_GLAZED_H, WALK_GLASS, side);
          wall(out, run, o0, top + WALK_GLAZED_H, top + WALK_GLAZED_H + 0.3, STONE, side);
        } else {
          wall(out, run, o0, top, top + 1.1, STONE, side == -1 ? 1 : -1);
          wall(out, run, o1, top, top + 1.1, STONE, side);
          strip(out, run, jsMin(o0, o1), jsMax(o0, o1), top + 1.1, STONE);
        }
      }
    }
    if (e.walkStyle == "glazed") strip(out, f, -outer - 0.2, outer + 0.2, top + WALK_GLAZED_H + 0.3, STONE);
    const double total = f.back().s;
    const double every = e.foot ? FOOT_PIER_EVERY : 25;
    const double first = e.foot && total < every ? total / 2 : every / 2;
    for (double s = first; s < total - jsMin(6, total / 2 - 0.01); s += every) {
      size_t k = 1;
      while (k < f.size() - 1 && f[k].s < s) k++;
      const Frame &p = f[k - 1], &q = f[k];
      const double t = (s - p.s) / jsMax(1e-6, q.s - p.s);
      const double x = p.x + (q.x - p.x) * t, z = p.z + (q.z - p.z) * t;
      const double yTop = p.y + (q.y - p.y) * t - (plainFoot ? FOOT_FASCIA : 0.9);
      const double yBot = ground(x, z) - 1 - drop;
      if (yTop - yBot < 1.2) continue;
      const double w = jsMax(1.2, (outer * 2) / 3) / 2;
      const double heading = std::atan2(p.nx, p.nz);
      if (!(under && under(x, z, w, yTop))) { pier(out, x, z, yBot, yTop, 0.6, w, heading); continue; }
      int stood = 0;
      for (int side : {-1, 1}) {
        const double cx = x + p.nx * side * (outer - 0.4), cz = z + p.nz * side * (outer - 0.4);
        if (under(cx, cz, 0.7, yTop)) continue;
        pier(out, cx, cz, ground(cx, cz) - 1 - drop, yTop, 0.7, 0.7, heading);
        stood++;
      }
      if (stood > 0) pier(out, x, z, yTop - 1.1, yTop, 0.7, outer, heading);
    }
  } else {
    struct End { Frame at; double ix, iz; };
    std::vector<End> ends;
    for (const auto& [at, next] : {std::pair<Frame, Frame>{f[0], f[std::min<size_t>(1, f.size() - 1)]}, std::pair<Frame, Frame>{f.back(), f[f.size() >= 2 ? f.size() - 2 : 0]}}) {
      const double l = jsOr1(jsHypot({next.x - at.x, next.z - at.z}));
      ends.push_back({at, (next.x - at.x) / l, (next.z - at.z) / l});
    }
    // (port) where a street or a tunnel runs beneath, the bank is a slab: a raised path the map has not as a bridge stood as a solid wall across the Stockton Tunnel's mouth
    std::vector<Frame> fine; std::vector<char> hollow; bool any = false;
    if (BANK_OPENS && under) { const double total = f.back().s; const int n = std::max(1, (int)std::ceil(total)); for (int i = 0; i <= n; i++) { const Frame fr = frameAt(f, total * i / n); bool h = false; for (double o : {-outer, 0., outer}) h = h || under(fr.x + fr.nx * o, fr.z + fr.nz * o, 0.3, fr.y); fine.push_back(fr); hollow.push_back(h); any = any || h; } }
    const Ground fill = [&](double x, double z) {
      if (any) { size_t k = 0; double best = 1e18; for (size_t i = 0; i < fine.size(); i++) if (const double d = jsHypot({fine[i].x - x, fine[i].z - z}); d < best) { best = d; k = i; } if (hollow[k]) return fine[k].y - 0.9; }
      for (const End& en : ends) {
        const double along = (x - en.at.x) * en.ix + (z - en.at.z) * en.iz;
        if (along < 1.5 && jsHypot({x - en.at.x, z - en.at.z}) < outer + 1) return ground(x + en.ix * (1.5 - along), z + en.iz * (1.5 - along));
      }
      return ground(x, z);
    };
    if (e.park || railBank) {
      for (int side : {-1, 1}) bank(out, f, side * outer, top, side, fill, railBank ? RAIL_BANK_SLOPE : 2);
    } else {
      const std::vector<Frame>& w = any ? fine : f;
      wall(out, w, -outer, 0, top, STONE, -1, fill);
      wall(out, w, outer, 0, top, STONE, 1, fill);
    }
    if (any) for (size_t i = 1; i < fine.size(); i++) {   // its underside, and the bank's faces on either hand of the opening
      if (hollow[i - 1] && hollow[i]) strip(out, {fine[i - 1], fine[i]}, -outer, outer, -0.9, UNDER, true);
      if (hollow[i - 1] != hollow[i]) { const Frame& fr = fine[i]; const double ax = fr.x - fr.nx * outer, az = fr.z - fr.nz * outer, bx = fr.x + fr.nx * outer, bz = fr.z + fr.nz * outer, d = hollow[i] ? 1 : -1, ya = jsMin(ground(ax, az), fr.y) - 0.3, yb = jsMin(ground(bx, bz), fr.y) - 0.3; Quad q = {{{ax, ya, az}, {bx, yb, bz}, {bx, fr.y - 0.85, bz}, {ax, fr.y - 0.85, az}}}; const V3 n3{-fr.nz * d, 0, fr.nx * d}; if (!((bx - ax) * n3[2] - (bz - az) * n3[0] > 0)) std::reverse(q.begin(), q.end()); out.quad(q, n3, UVQ, STONE, FIXED_); }
    }
    for (const End& en : ends) {
      const Frame& fr = en.at;
      auto corner = [&](int side) { return std::pair<double, double>{fr.x + fr.nx * side * outer, fr.z + fr.nz * side * outer}; };
      double below = INFINITY;
      for (int side : {-1, 1}) { const auto [x, z] = corner(side); below = jsMin(below, ground(x - en.ix * 0.6, z - en.iz * 0.6)); }
      if (fr.y - below < 1.2) continue;
      if (any && hollow[&en == &ends[0] ? 0 : hollow.size() - 1]) continue;
      const auto [ax, az] = corner(-1);
      const auto [bx, bz] = corner(1);
      Quad quad = {{{ax, below - 0.3, az}, {bx, below - 0.3, bz}, {bx, fr.y + top, bz}, {ax, fr.y + top, az}}};
      const V3 n{-en.ix, 0, -en.iz};
      const double cross = (bx - ax) * -en.iz - (bz - az) * -en.ix;
      if (!(cross > 0)) std::reverse(quad.begin(), quad.end());
      out.quad(quad, n, UVQ, STONE, FIXED_);
    }
  }
}

// ---- rails ----
struct Rect { double x0, z0, x1, z1; };
inline bool mineIn(const Rect* rect, double x, double z) { return !rect || (x >= rect->x0 && x < rect->x1 && z >= rect->z0 && z < rect->z1); }

// bridges.ts:~830 parisViaduct
inline void parisViaduct(MeshBuilder& out, const std::vector<Frame>& f, Terrain& terrain, const Rgb& iron, const Rect* rect,
                         const std::vector<XZ>& stations, const std::vector<std::vector<XZ>>& leaps) {
  const double half = 2.3;
  auto mine = [&](double x, double z) { return mineIn(rect, x, z); };
  const double total = f.back().s;
  const double SPAN = 20;
  const Rgb light{iron[0] * 1.35, iron[1] * 1.35, iron[2] * 1.35};
  const Rgb stone{0.72, 0.68, 0.6};
  auto at = [&](double s) { return frameAt(f, s); };
  auto P = [](const Frame& fr, double o, double dy) { return V3{fr.x + fr.nx * o, fr.y + dy, fr.z + fr.nz * o}; };
  for (double s = 0; s < total - 1e-6; s += 1) {
    const double s1 = jsMin(total, s + 1);
    const Frame a = at(s), b = at(s1);
    if (!mine((a.x + b.x) / 2, (a.z + b.z) / 2)) continue;
    auto depth = [&](double q) {
      const double u = std::fmod(std::fmod(q, SPAN) + SPAN, SPAN) / SPAN;
      return 0.55 + 1.1 * std::pow(std::fabs(u - 0.5) * 2, 2.2);
    };
    out.quad({{P(a, -half, 0), P(a, half, 0), P(b, half, 0), P(b, -half, 0)}}, {0, 1, 0}, UVQ, light, FIXED_);
    for (double g : {-0.72, 0.72}) out.quad({{P(a, g - 0.05, 0.16), P(a, g + 0.05, 0.16), P(b, g + 0.05, 0.16), P(b, g - 0.05, 0.16)}}, {0, 1, 0}, UVQ, {0.62, 0.63, 0.64}, FIXED_);
    for (int side : {-1, 1}) {
      const double o = side * half;
      Quad q = {{P(a, o, -depth(s)), P(b, o, -depth(s1)), P(b, o, 0.35), P(a, o, 0.35)}};
      if (side < 0) std::reverse(q.begin(), q.end());
      out.quad(q, {a.nx * side, 0, a.nz * side}, UVQ, iron, FIXED_);
    }
    out.quad({{P(a, half, -0.5), P(a, -half, -0.5), P(b, -half, -0.5), P(b, half, -0.5)}}, {0, -1, 0}, UVQ, {iron[0] * 0.7, iron[1] * 0.7, iron[2] * 0.7}, FIXED_);
    if (BEAMS) {   // (port) the floor beams, one every three metres, and two stringers under the rails
      const Rgb c{iron[0] * 0.85, iron[1] * 0.85, iron[2] * 0.85}; const auto bar = [&](const V3& p0, const V3& p1, double hx, double hz, double deep) { const auto g = [&](const V3& v, double e, double h) { return V3{v[0] + hx * e, v[1] + h, v[2] + hz * e}; }; out.quad({{g(p0, -1, -deep), g(p0, 1, -deep), g(p1, 1, -deep), g(p1, -1, -deep)}}, {0, -1, 0}, UVQ, c, FIXED_); const double l = std::hypot(hx, hz); for (int e : {-1, 1}) { Quad u = {{g(p0, e * .5, -deep), g(p1, e * .5, -deep), g(p1, e * .5, .02), g(p0, e * .5, .02)}}; if (e > 0) std::reverse(u.begin(), u.end()); out.quad(u, {hx / l * e, 0, hz / l * e}, UVQ, c, FIXED_); } };
      if ((long)std::lround(s) % 3 == 0) bar(P(a, -half, -0.5), P(a, half, -0.5), -a.nz * .15, a.nx * .15, 0.5); for (double g : {-0.72, 0.72}) bar(P(b, g, -0.5), P(a, g, -0.5), a.nx * .12, a.nz * .12, 0.36);
    }
  }
  int k = 0;
  for (double s = SPAN; s < total - 2; s += SPAN, k++) {
    const Frame fr = at(s);
    if (!mine(fr.x, fr.z)) continue;
    bool leap = false;
    for (const auto& r : leaps) if (inOutline(r, fr.x, fr.z, 2)) { leap = true; break; }
    if (leap) continue;
    const double heading = std::atan2(fr.nx, fr.nz);
    if (k % 4 == 0) {
      const double g = terrain.heightAt(fr.x, fr.z);
      if (fr.y - g < 2) continue;
      pier(out, fr.x, fr.z, g - 0.3, fr.y - 1.6, 0.9, half + 0.5, heading);
      box(out, fr.x, fr.y - 1.55, fr.z, 1.0, 0.12, 1.0, stone, FIXED_);
      continue;
    }
    for (int side : {-1, 1}) {
      const double cx = fr.x + fr.nx * side * (half - 0.4), cz = fr.z + fr.nz * side * (half - 0.4);
      const double g = terrain.heightAt(cx, cz);
      if (fr.y - g < 2) continue;
      prism(out, cx, cz, g, g + 0.5, 0.42, 8, iron, FIXED_, 0.36);
      prism(out, cx, cz, g + 0.5, fr.y - 2.1, 0.24, 8, light, FIXED_, 0.2);
      prism(out, cx, cz, fr.y - 2.1, fr.y - 1.6, 0.2, 8, iron, FIXED_, 0.45);
    }
    pier(out, fr.x, fr.z, fr.y - 1.75, fr.y - 1.5, 0.25, half, heading);
  }
  for (const XZ& st : stations) {
    bool have = false; double bs = 0, bd = 0;
    for (double s = 0; s <= total; s += 2) {
      const Frame fr = at(s);
      const double d = jsHypot({fr.x - st.x, fr.z - st.z});
      if (!have || d < bd) { bs = s; bd = d; have = true; }
    }
    if (!have || bd > 40) continue;
    const Rgb glass{0.55, 0.66, 0.7};
    for (double s = jsMax(0, bs - 36); s < jsMin(total, bs + 36) - 1e-6; s += 2) {
      const double s1 = jsMin(total, s + 2);
      const Frame a = at(s), b = at(s1);
      if (!mine((a.x + b.x) / 2, (a.z + b.z) / 2)) continue;
      for (int side : {-1, 1}) {
        const double o0 = side * half, o1 = side * (half + 2.8);
        const double lo = jsMin(o0, o1), hi = jsMax(o0, o1);
        out.quad({{P(a, lo, 0.9), P(a, hi, 0.9), P(b, hi, 0.9), P(b, lo, 0.9)}}, {0, 1, 0}, UVQ, {0.62, 0.6, 0.56}, FIXED_);
        Quad q = {{P(a, o1, -0.6), P(b, o1, -0.6), P(b, o1, 0.9), P(a, o1, 0.9)}};
        if (side < 0) std::reverse(q.begin(), q.end());
        out.quad(q, {a.nx * side, 0, a.nz * side}, UVQ, iron, FIXED_);
        if (std::fmod(jsRound(s), 6) == 0) {
          const V3 c = P(a, side * (half + 2.5), 0.9);
          box(out, c[0], c[1] + 1.9, c[2], 0.07, 1.9, 0.07, iron, FIXED_);
        }
      }
      const double W = half + 2.8;
      const int seg = 6;
      for (int i = 0; i < seg; i++) {
        const double t0 = (double)i / seg, t1 = (double)(i + 1) / seg;
        const double o0 = -W + 2 * W * t0, o1 = -W + 2 * W * t1;
        const double y0 = 4.7 + std::sin(M_PI * t0) * 1.2, y1 = 4.7 + std::sin(M_PI * t1) * 1.2;
        out.quad({{P(a, o0, y0), P(a, o1, y1), P(b, o1, y1), P(b, o0, y0)}}, {0, 1, 0}, UVQ, glass, FIXED_);
      }
    }
  }
}

// bridges.ts:~920 METRO
namespace METRO {
TUNE(double, twinMin, 2.0); TUNE(double, twinMax, 6.0); TUNE(double, outer, 2.25); TUNE(double, span, 20); TUNE(double, girderDepth, 1.05); TUNE(double, rail, 1.15); TUNE(double, panel, 1.25); TUNE(double, girderT, 0.25);
TUNE(int, pierEvery, 6); constexpr double pierLen = 1.7;
TUNE(double, colR, 0.3); TUNE(double, colTopR, 0.26); constexpr int colSides = 16;
TUNE(double, plinthH, 0.9); TUNE(double, plinthHalf, 0.45); TUNE(double, capH, 0.35); TUNE(double, capR, 0.44); TUNE(double, abacusHalf, 0.5); TUNE(double, line2Z, 1500);
TUNE(double, stHalf, 36); TUNE(double, stPlatform, 2.9); TUNE(double, stWallIron, 1.1); TUNE(double, stWallTop, 3.4); TUNE(double, stRoof, 4.6); TUNE(double, stRoofRise, 1.3);
}
struct MetroLook { Rgb iron, col, stone; };
inline const MetroLook& metroLook(bool l2) {
  static const MetroLook l6{{0.5, 0.52, 0.52}, {0.74, 0.74, 0.71}, {0.74, 0.7, 0.62}}, l2s{{0.4, 0.46, 0.44}, {0.36, 0.41, 0.39}, {0.72, 0.68, 0.6}};
  return l2 ? l2s : l6;
}
struct Twin { double id; std::vector<Frame> f; };

inline std::optional<double> twinOffset(const Frame& fr, const std::vector<Twin>& twins) {
  std::optional<double> best;
  for (const Twin& t : twins) {
    for (size_t i = 1; i < t.f.size(); i++) {
      const Frame &a = t.f[i - 1], &b = t.f[i];
      const double dx = b.x - a.x, dz = b.z - a.z;
      const double L2 = jsOr1(dx * dx + dz * dz);
      const double u = jsMax(0, jsMin(1, ((fr.x - a.x) * dx + (fr.z - a.z) * dz) / L2));
      const double px = a.x + dx * u - fr.x, pz = a.z + dz * u - fr.z;
      const double d = jsHypot({px, pz});
      if (d < METRO::twinMin || d > METRO::twinMax) continue;
      const double o = px * fr.nx + pz * fr.nz;
      if (!best || std::fabs(o) < std::fabs(*best)) best = o;
    }
  }
  return best;
}

inline void metroViaduct(MeshBuilder& out, double id, const std::vector<Frame>& f, Terrain& terrain, const Rect* rect, const std::vector<XZ>& stations,
                         const std::vector<std::vector<XZ>>& leaps, const std::vector<Twin>& twins) {
  namespace M = METRO;
  auto mine = [&](double x, double z) { return mineIn(rect, x, z); };
  const double total = f.back().s;
  if (total < 1) return;
  const MetroLook& look = metroLook(f[0].z > M::line2Z);
  const Rgb iron = look.iron, col = look.col, stone = look.stone;
  const Rgb light{iron[0] * 1.2, iron[1] * 1.2, iron[2] * 1.2}, dark{iron[0] * 0.7, iron[1] * 0.7, iron[2] * 0.7};
  auto at = [&](double s) { return frameAt(f, s); };
  auto nearestS = [&](double qx, double qz) {
    double bs = 0, bd = INFINITY;
    for (size_t i = 1; i < f.size(); i++) {
      const Frame &a = f[i - 1], &b = f[i];
      const double dx = b.x - a.x, dz = b.z - a.z;
      const double L2 = jsOr1(dx * dx + dz * dz);
      const double u = jsMax(0, jsMin(1, ((qx - a.x) * dx + (qz - a.z) * dz) / L2));
      const double d = jsHypot({a.x + dx * u - qx, a.z + dz * u - qz});
      if (d < bd) { bd = d; bs = a.s + (b.s - a.s) * u; }
    }
    return std::pair<double, double>{bs, bd};
  };
  auto P = [](const Frame& fr, double o, double dy) { return V3{fr.x + fr.nx * o, fr.y + dy, fr.z + fr.nz * o}; };
  auto across = [&](const Frame& a, const Frame& b, double o, double y0a, double y0b, double y1a, double y1b, double side, const Rgb& c) {
    Quad q = {{P(a, o, y0a), P(b, o, y0b), P(b, o, y1b), P(a, o, y1a)}};
    if (side < 0) std::reverse(q.begin(), q.end());
    out.quad(q, {a.nx * side, 0, a.nz * side}, UVQ, c, FIXED_);
  };
  struct Sides { double inner; std::vector<int> outs; };
  auto sides = [&](const Frame& fr) {
    const auto d = twinOffset(fr, twins);
    if (!d) return Sides{0, {-1, 1}};
    return Sides{*d / 2, {*d > 0 ? -1 : 1}};
  };
  for (double s = 0; s < total - 1e-6; s += 1) {
    const double s1 = jsMin(total, s + 1);
    const Frame a = at(s), b = at(s1);
    if (!mine((a.x + b.x) / 2, (a.z + b.z) / 2)) continue;
    const Sides sd = sides(a);
    for (double g : {-0.72, 0.72}) out.quad({{P(a, g - 0.05, 0.16), P(a, g + 0.05, 0.16), P(b, g + 0.05, 0.16), P(b, g - 0.05, 0.16)}}, {0, 1, 0}, UVQ, {0.62, 0.63, 0.64}, FIXED_);
    for (int side : sd.outs) {
      const double o = side * M::outer;
      const double lo = sd.outs.size() == 2 ? jsMin(o, 0) : jsMin(sd.inner, o);
      const double hi = sd.outs.size() == 2 ? jsMax(o, 0) : jsMax(sd.inner, o);
      out.quad({{P(a, lo, 0), P(a, hi, 0), P(b, hi, 0), P(b, lo, 0)}}, {0, 1, 0}, UVQ, {0.33, 0.32, 0.3}, FIXED_);
      out.quad({{P(a, hi, -M::girderDepth * 0.6), P(a, lo, -M::girderDepth * 0.6), P(b, lo, -M::girderDepth * 0.6), P(b, hi, -M::girderDepth * 0.6)}}, {0, -1, 0}, UVQ, dark, FIXED_);
      if (BEAMS) {   // (port) under the plate: a floor beam every three metres from girder to girder, and a stringer under each rail
        const double top = -M::girderDepth * 0.6, low = -M::girderDepth * 0.97; const Rgb face{iron[0] * 0.85, iron[1] * 0.85, iron[2] * 0.85};
        const auto bar = [&](const V3& p0, const V3& p1, double hx, double hz, double y0, double y1, const V3& nn) { const auto g = [&](const V3& v, double e, double y) { return V3{v[0] + hx * e, v[1] + y, v[2] + hz * e}; };
          out.quad({{g(p0, -1, y1), g(p0, 1, y1), g(p1, 1, y1), g(p1, -1, y1)}}, {0, -1, 0}, UVQ, dark, FIXED_); for (double e : {-1., 1.}) out.quad({{g(p0, e, y1), g(p1, e, y1), g(p1, e, y0), g(p0, e, y0)}}, {nn[0] * e, 0, nn[2] * e}, UVQ, face, FIXED_); };
        if ((long)std::lround(s) % 3 == 0) bar(P(a, lo, 0), P(a, hi, 0), a.nz * .13, -a.nx * .13, top, low, {a.nz, 0, -a.nx}); for (double g : {-0.72, 0.72}) if (g > lo && g < hi) bar(P(a, g, 0), P(b, g, 0), a.nx * .10, a.nz * .10, top, top - (top - low) * .7, {a.nx, 0, a.nz});
      }
      const double t = M::girderT / 2;
      across(a, b, o + side * t, -M::girderDepth, -M::girderDepth, 0.25, 0.25, side, iron);
      across(a, b, o - side * t, -M::girderDepth, -M::girderDepth, 0.25, 0.25, -side, dark);
      out.quad({{P(a, o + t, -M::girderDepth), P(a, o - t, -M::girderDepth), P(b, o - t, -M::girderDepth), P(b, o + t, -M::girderDepth)}}, {0, -1, 0}, UVQ, dark, FIXED_);
      out.quad({{P(a, o - t, 0.25), P(a, o + t, 0.25), P(b, o + t, 0.25), P(b, o - t, 0.25)}}, {0, 1, 0}, UVQ, light, FIXED_);
      across(a, b, o, M::rail - 0.08, M::rail - 0.08, M::rail, M::rail, side, light);
      across(a, b, o, M::rail - 0.08, M::rail - 0.08, M::rail, M::rail, -side, light);
    }
  }
  for (double s = 0; s + M::panel <= total; s += M::panel) {
    const Frame a = at(s), b = at(s + M::panel);
    if (!mine((a.x + b.x) / 2, (a.z + b.z) / 2)) continue;
    const Sides sd = sides(a);
    for (int side : sd.outs) {
      const double o = side * M::outer;
      const double w = 0.05;
      for (bool up : {true, false}) {
        const double y0 = up ? 0.25 : M::rail - 0.08, y1 = up ? M::rail - 0.08 : 0.25;
        const V3 A0 = P(a, o, y0), B1 = P(b, o, y1);
        const double ex = (b.x - a.x) / M::panel * w, ez = (b.z - a.z) / M::panel * w;
        Quad q = {{{A0[0] - ex, A0[1], A0[2] - ez}, {A0[0] + ex, A0[1], A0[2] + ez}, {B1[0] + ex, B1[1], B1[2] + ez}, {B1[0] - ex, B1[1], B1[2] - ez}}};
        out.quad(q, {a.nx * side, 0, a.nz * side}, UVQ, iron, FIXED_);
        std::reverse(q.begin(), q.end());
        out.quad(q, {-a.nx * side, 0, -a.nz * side}, UVQ, iron, FIXED_);
      }
    }
  }
  struct Bent { double s; int k; };
  std::vector<Bent> bents;
  auto leadsAt = [&](const Frame& fr) {
    for (const Twin& t : twins) if (t.id < id && twinOffset(fr, {t})) return false;
    return true;
  };
  int k0 = 0;
  for (double s = M::span / 2; s < total - 2; s += M::span, k0++) if (leadsAt(at(s))) bents.push_back({s, k0});
  for (const Twin& t : twins) {
    if (t.id > id) continue;
    const double tt = t.f.back().s;
    int k = 0;
    for (double s = M::span / 2; s < tt - 2; s += M::span, k++) {
      const Frame q = frameAt(t.f, s);
      if (rect && (q.x < rect->x0 - 10 || q.x > rect->x1 + 10 || q.z < rect->z0 - 10 || q.z > rect->z1 + 10)) continue;
      const auto [best, bd] = nearestS(q.x, q.z);
      if (bd >= M::twinMin && bd <= M::twinMax && best > 0.5 && best < total - 0.5) bents.push_back({best, k});
    }
  }
  std::vector<double> halls;
  for (const XZ& st : stations) { const auto b = nearestS(st.x, st.z); if (b.second <= 40) halls.push_back(b.first); }
  for (const Bent& bt : bents) {
    const double s = bt.s; const int k = bt.k;
    const Frame fr = at(s);
    if (!mine(fr.x, fr.z)) continue;
    bool leap = false;
    for (const auto& r : leaps) if (inOutline(r, fr.x, fr.z, 2)) { leap = true; break; }
    if (leap) continue;
    const Sides sd = sides(fr);
    const double heading = std::atan2(fr.nx, fr.nz);
    bool atHallEnd = false;
    for (double h : halls) if (std::fabs(std::fabs(s - h) - M::stHalf) < M::span / 2) { atHallEnd = true; break; }
    const bool masonry = atHallEnd || (M::pierEvery > 0 && k % M::pierEvery == M::pierEvery - 1);
    for (int side : sd.outs) {
      const double o = side * M::outer;
      const double lo = sd.outs.size() == 2 ? -M::outer - 0.5 : jsMin(sd.inner, o + side * 0.5);
      const double hi = sd.outs.size() == 2 ? M::outer + 0.5 : jsMax(sd.inner, o + side * 0.5);
      const int spanB = sd.outs.size() == 2 ? 1 : 0;
      const double mid = (lo + hi) / 2;
      const double cx = fr.x + fr.nx * mid, cz = fr.z + fr.nz * mid;
      const double half = (hi - lo) / 2;
      if (spanB && side > 0) continue;
      const double g = terrain.heightAt(fr.x + fr.nx * o, fr.z + fr.nz * o);
      if (fr.y - g < 2.5) continue;
      if (masonry) {
        pier(out, cx, cz, g - 0.3, fr.y - M::girderDepth - 0.25, M::pierLen / 2, half, heading, stone);
        pier(out, cx, cz, g - 0.3, g + 0.8, M::pierLen / 2 + 0.15, half + 0.15, heading, {stone[0] * 0.85, stone[1] * 0.85, stone[2] * 0.85});
        pier(out, cx, cz, fr.y - M::girderDepth - 0.4, fr.y - M::girderDepth, M::pierLen / 2 + 0.2, half + 0.2, heading, stone);
        continue;
      }
      pier(out, cx, cz, fr.y - M::girderDepth - 0.55, fr.y - M::girderDepth + 0.05, 0.3, half, heading, dark);
      const std::vector<int> cols = spanB ? std::vector<int>{-1, 1} : std::vector<int>{side};
      for (int sdn : cols) {
        const double px = fr.x + fr.nx * sdn * M::outer, pz = fr.z + fr.nz * sdn * M::outer;
        const double gy = terrain.heightAt(px, pz);
        const double top = fr.y - M::girderDepth - 0.55;
        if (top - gy < 2) continue;
        box(out, px, gy - 0.2 + (M::plinthH + 0.2) / 2, pz, M::plinthHalf, (M::plinthH + 0.2) / 2, M::plinthHalf, col, FIXED_);
        prism(out, px, pz, gy + M::plinthH, top - M::capH - 0.12, M::colR, M::colSides, col, FIXED_, M::colTopR, false);
        prism(out, px, pz, top - M::capH - 0.12, top - 0.12, M::colTopR, M::colSides, col, FIXED_, M::capR);
        box(out, px, top - 0.06, pz, M::abacusHalf, 0.06, M::abacusHalf, col, FIXED_);
      }
    }
  }
  const Rgb glass{0.55, 0.66, 0.7};
  for (double h : halls) {
    for (double s = jsMax(0, h - M::stHalf); s < jsMin(total, h + M::stHalf) - 1e-6; s += 2) {
      const double s1 = jsMin(total, s + 2);
      const Frame a = at(s), b = at(s1);
      if (!mine((a.x + b.x) / 2, (a.z + b.z) / 2)) continue;
      const Sides sd = sides(a);
      for (int side : sd.outs) {
        const double o0 = side * (M::outer - 0.6), o1 = side * (M::outer - 0.6 + M::stPlatform);
        const double lo = jsMin(o0, o1), hi = jsMax(o0, o1);
        out.quad({{P(a, lo, 0.9), P(a, hi, 0.9), P(b, hi, 0.9), P(b, lo, 0.9)}}, {0, 1, 0}, UVQ, {0.62, 0.6, 0.56}, FIXED_);
        across(a, b, o1, -M::girderDepth, -M::girderDepth, 0.9 + M::stWallIron, 0.9 + M::stWallIron, side, iron);
        across(a, b, o1, 0.9 + M::stWallIron, 0.9 + M::stWallIron, M::stWallTop, M::stWallTop, side, glass);
        across(a, b, o1 - side * 0.05, 0.9, 0.9, M::stWallTop, M::stWallTop, -side, glass);
        if (std::fmod(jsRound(s), 6) == 0) {
          const V3 c = P(a, o1, 0.9);
          box(out, c[0], (0.9 + M::stRoof) / 2 + a.y, c[2], 0.08, (M::stRoof - 0.9) / 2, 0.08, iron, FIXED_);
        }
        const double mid = sd.outs.size() == 2 ? 0 : sd.inner;
        const int seg = 4;
        for (int i = 0; i < seg; i++) {
          const double u0 = (double)i / seg, u1 = (double)(i + 1) / seg;
          const double x0 = o1 + (mid - o1) * u0, x1 = o1 + (mid - o1) * u1;
          const double y0 = M::stRoof + std::sin(M_PI / 2 * u0) * M::stRoofRise, y1 = M::stRoof + std::sin(M_PI / 2 * u1) * M::stRoofRise;
          Quad q = {{P(a, x0, y0), P(b, x0, y0), P(b, x1, y1), P(a, x1, y1)}};
          if (side < 0) std::reverse(q.begin(), q.end());
          out.quad(q, {0, 1, 0}, UVQ, glass, FIXED_);
        }
      }
    }
  }
}

struct ParisRail { const std::vector<XZ>* stations; const std::vector<std::vector<XZ>>* leaps; const std::vector<PackedRail>* twins; };

// bridges.ts:~790 An elevated railway: a 0.6 m deck under the track, and a steel bent every 15 m.
inline void railDeck(MeshBuilder& out, const PackedRail& r, Terrain& terrain, const Rgb& colour, const Rect* rect, const ParisRail* paris) {
  const std::vector<XZ> pts = unpackPoints(r.points);
  if (pts.size() < 2 || !r.heights) return;
  const std::vector<Frame> f = frames(pts, *r.heights);
  if (paris && r.kind == "subway") {
    std::vector<Twin> tw;
    if (paris->twins) for (const PackedRail& t : *paris->twins) {
      if (&t == &r || t.id == r.id || t.kind != "subway" || !t.bridge || !t.heights || t.points.size() < 4) continue;
      tw.push_back({t.id, frames(unpackPoints(t.points), *t.heights)});
    }
    metroViaduct(out, r.id, f, terrain, rect, *paris->stations, *paris->leaps, tw);
    return;
  }
  if (paris) { parisViaduct(out, f, terrain, colour, rect, {}, *paris->leaps); return; }
  const double half = 2.2;
  auto mine = [&](double x, double z) { return mineIn(rect, x, z); };
  for (size_t i = 1; i < f.size();) {
    if (!mine((f[i - 1].x + f[i].x) / 2, (f[i - 1].z + f[i].z) / 2)) { i++; continue; }
    const size_t i0 = i - 1;
    while (i < f.size() && mine((f[i - 1].x + f[i].x) / 2, (f[i - 1].z + f[i].z) / 2)) i++;
    const std::vector<Frame> run(f.begin() + i0, f.begin() + i);
    strip(out, run, -half, half, 0, {colour[0] * 1.3, colour[1] * 1.3, colour[2] * 1.3});
    wall(out, run, -half, -0.6, 0, colour, -1);
    wall(out, run, half, -0.6, 0, colour, 1);
    strip(out, run, -half, half, -0.6, colour, true);
  }
  const double total = f.back().s;
  for (double s = 7.5; s < total; s += 15) {
    size_t k = 1;
    while (k < f.size() - 1 && f[k].s < s) k++;
    const Frame &p = f[k - 1], &q = f[k];
    const double t = (s - p.s) / jsMax(1e-6, q.s - p.s);
    const double x = p.x + (q.x - p.x) * t, z = p.z + (q.z - p.z) * t;
    const double y = p.y + (q.y - p.y) * t - 0.6;
    if (!mine(x, z)) continue;
    for (int side : {-1, 1}) {
      const double cx = x + p.nx * side * (half + 0.3), cz = z + p.nz * side * (half + 0.3);
      const double g = terrain.heightAt(cx, cz);
      if (y - g < 1) continue;
      pier(out, cx, cz, g, y, 0.2, 0.2, 0);
    }
    pier(out, x, z, y - 0.5, y, 0.25, half + 0.5, std::atan2(p.nx, p.nz));
  }
}

}  // namespace br

// city.ts:3275 decksNear (run by the S0 prologue of every tile build): a raised footway close to a raised road widens that road's deck pavement and is
// marked covered (it is still drawn: outsideCovers(e) is [e] where no landmark footprint stands)
inline void decksNear(City& c, const std::string& k) {
  const auto [tx, tz] = keyTile(k);
  std::vector<const PackedEdge*> edges;
  for (int dz = -1; dz <= 1; dz++) for (int dx = -1; dx <= 1; dx++) if (const auto* l = c.edgesIn.find(City::key(tx + dx, tz + dz))) for (const PackedEdge& e : *l) edges.push_back(&e);
  std::vector<const PackedEdge*> raisedRoads;
  for (const PackedEdge* e : edges) if (c.raisedIds.has(e->id) && (!e->foot || (e->name && br::bridgeStyle(*e->name)))) raisedRoads.push_back(e);
  for (const PackedEdge* e : edges) {
    if (!e->foot || !c.raisedIds.has(e->id) || c.coveredDecks.has(e->id)) continue;
    if (e->name && !e->name->empty() && br::bridgeStyle(*e->name)) continue;
    const size_t mid = (size_t)std::floor(e->points.size() / 4.0) * 2;
    const double mx = e->points[mid], mz = e->points[mid + 1];
    for (const PackedEdge* r : raisedRoads) {
      double d = INFINITY;
      for (size_t i = 2; i < r->points.size(); i += 2) {
        const double ax = r->points[i - 2], az = r->points[i - 1], bx = r->points[i], bz = r->points[i + 1];
        const double sx = bx - ax, sz = bz - az;
        const double l2 = jsOr1(sx * sx + sz * sz);
        const double t = jsMax(0, jsMin(1, ((mx - ax) * sx + (mz - az) * sz) / l2));
        d = jsMin(d, jsHypot({mx - ax - sx * t, mz - az - sz * t}));
      }
      if (d >= r->width / 2 + r->walk + 8) continue;
      c.coveredDecks.add(e->id);
      const double* w0 = c.deckWalk.find(r->id);
      c.deckWalk.set(r->id, jsMax(w0 ? *w0 : r->walk, d + e->width / 2 - r->width / 2));
      break;
    }
  }
}

// ---- S15 (city.ts:6239-6403) ----
inline void buildBridges(City& c, TileBuild& T) {
  using namespace br;
  if (c.coverEdges) c.coverEdges(T.k);  // city.ts:3890 (buildSteps' first line; no-op without landmark covers)
  decksNear(c, T.k);
  if (c.off.count("bridges")) return;
  const std::string& k = T.k;
  Terrain& terrain = *c.terrain;
  MeshBuilder decks;
  struct Low { std::vector<XZ> pts; std::vector<double> h; double half, id; };
  std::vector<Low> lower; bool lowerSet = false;
  const auto [dtx, dtz] = keyTile(k);
  auto underDeck = [&](double self) -> Under {
    return [&, self](double x, double z, double r, double y) {
      if (!lowerSet) {
        lowerSet = true;
        for (int dz = -1; dz <= 1; dz++) for (int dx = -1; dx <= 1; dx++) if (const auto* l = c.edgesIn.find(City::key(dtx + dx, dtz + dz)))
          for (const PackedEdge& o : *l) {
            if (o.foot || !o.heights || (o.tunnel && !o.bore)) continue;
            lower.push_back({unpackPoints(o.points), *o.heights, o.width / 2 + 0.5, o.id});
          }
        for (const auto& q : c.boresSeen) if (q.second.heights && std::hypot(q.second.points[0] - (dtx + .5) * c.TILE, q.second.points[1] - (dtz + .5) * c.TILE) < 2000) lower.push_back({unpackPoints(q.second.points), *q.second.heights, q.second.width / 2 + std::min(1.8, q.second.walk) + 0.5, q.second.id});   // the tunnels in tubes are not among the surface streets: the end of the Bush Street bridge stood across the Stockton Tunnel's mouth
      }
      for (const Low& o : lower) {
        if (o.id == self) continue;
        for (size_t i = 1; i < o.pts.size(); i++) {
          const XZ a = o.pts[i - 1];
          const double dx = o.pts[i].x - a.x, dz = o.pts[i].z - a.z;
          const double t = jsMax(0, jsMin(1, ((x - a.x) * dx + (z - a.z) * dz) / jsOr1Eps(dx * dx + dz * dz)));
          if (jsHypot({a.x + dx * t - x, a.z + dz * t - z}) > o.half + r) continue;
          if (o.h[i - 1] + (o.h[i] - o.h[i - 1]) * t < y - 2.5) return true;
        }
      }
      return false;
    };
  };
  struct Raised { double id; std::vector<XZ> pts; std::vector<double> h; double half, road; };
  // the tile's edges, then its eight neighbours' (dz outer, dx inner; not the tile itself again)
  std::vector<const PackedEdge*> near9;
  if (const auto* l = c.edgesIn.find(k)) for (const PackedEdge& o : *l) near9.push_back(&o);
  for (int dz = -1; dz <= 1; dz++) for (int dx = -1; dx <= 1; dx++) if ((dx || dz)) if (const auto* l = c.edgesIn.find(City::key(dtx + dx, dtz + dz))) for (const PackedEdge& o : *l) near9.push_back(&o);
  std::vector<Raised> raisedHere;
  for (const PackedEdge* o : near9) if (c.raisedIds.has(o->id) && o->heights)
    raisedHere.push_back({o->id, unpackPoints(o->points), *o->heights, (o->foot ? o->width / 2 : o->width / 2 + jsMax(0.6, o->walk)) + 0.3, o->foot ? 0 : o->width / 2});
  auto nearestRun = [](const std::vector<XZ>& pts, const std::vector<double>& h, double half, bool clampT, double x, double z, double y, double tol, bool signedDy) {
    (void)signedDy;
    for (size_t i = 1; i < pts.size(); i++) {
      const XZ a = pts[i - 1];
      const double dx = pts[i].x - a.x, dz = pts[i].z - a.z;
      const double t = jsMax(0, jsMin(1, ((x - a.x) * dx + (z - a.z) * dz) / jsOr1Eps(dx * dx + dz * dz)));
      (void)clampT;
      if (jsHypot({a.x + dx * t - x, a.z + dz * t - z}) > half) continue;
      if (std::fabs(h[i - 1] + (h[i] - h[i - 1]) * t - y) < tol) return true;
    }
    return false;
  };
  auto besideOf = [&](double self) -> Pred3 {
    return [&, self](double x, double z, double y) {
      for (const Raised& o : raisedHere) { if (o.id == self) continue; if (nearestRun(o.pts, o.h, o.half, true, x, z, y, 1.5, false)) return true; }
      return false;
    };
  };
  auto carriageOf = [&](double self) -> Pred3 {
    return [&, self](double x, double z, double y) {
      for (const Raised& o : raisedHere) { if (o.id == self || o.road <= 0) continue; if (nearestRun(o.pts, o.h, o.road, true, x, z, y, 1.5, false)) return true; }
      return false;
    };
  };
  const bool paris = c.region["viaduct"].type == Json::Str && c.region["viaduct"].s == "paris";
  auto trackAt = [&](double x, double z, double r) { return c.trackNear(x, z, r); };
  std::vector<Raised> groundHere;
  if (paris) for (const PackedEdge* o : near9) if (!o->foot && !o->tunnel && o->heights && !c.raisedIds.has(o->id))
    groundHere.push_back({o->id, unpackPoints(o->points), *o->heights, o->width / 2 + jsMax(0.6, o->walk), 0});
  Pred3 onGroundStreet = [&](double x, double z, double y) {
    for (const Raised& o : groundHere) {
      for (size_t i = 1; i < o.pts.size(); i++) {
        const XZ a = o.pts[i - 1];
        const double dx = o.pts[i].x - a.x, dz = o.pts[i].z - a.z;
        const double t = ((x - a.x) * dx + (z - a.z) * dz) / jsOr1Eps(dx * dx + dz * dz);
        if (t < 0 || t > 1 || jsHypot({a.x + dx * t - x, a.z + dz * t - z}) > o.half) continue;
        if (std::fabs(o.h[i - 1] + (o.h[i] - o.h[i - 1]) * t - y) < 1.5) return true;
      }
    }
    return false;
  };
  auto footClear = [&](double self) -> Pred3 { Pred3 on = carriageOf(self); return [on, &onGroundStreet](double x, double z, double y) { return on(x, z, y) || onGroundStreet(x, z, y); }; };
  OMap<std::string, MeshBuilder> lidRoads;
  // (port) A raised road looks like any road: its roadway goes into the road group, with lines of its own (T.markings is draped on the ground: not for decks).
  MeshBuilder deckMarks;
  const auto append = [](MeshBuilder& o, const MeshBuilder& b) {
    const uint32_t n0 = (uint32_t)(o.positions.size() / 3);
    o.positions.insert(o.positions.end(), b.positions.begin(), b.positions.end());
    o.normals.insert(o.normals.end(), b.normals.begin(), b.normals.end());
    o.uvs.insert(o.uvs.end(), b.uvs.begin(), b.uvs.end());
    o.colors.insert(o.colors.end(), b.colors.begin(), b.colors.end());
    for (uint32_t ix : b.indices) o.indices.push_back(ix + n0);
  };
  // (port) Two raised ways meeting at an angle end square: the wedge left open on the outer side of the node is closed by a fan (no lines on it).
  struct DeckEnd { double id, x, y, z, nx, nz, s, ux, uz, half; std::string drawn; };
  std::vector<DeckEnd> deckEnds;
  // quads drawn along a straight run, cut at the frames and laid on them
  const auto bend = [&](MeshBuilder& o, const MeshBuilder& m, const std::vector<Frame>& f, double lift) {
    for (size_t i = 1; i < f.size(); i++) {
      const Frame &p = f[i - 1], &q = f[i]; if (q.s - p.s < 0.02) continue;
      for (size_t v = 0; v + 3 < m.positions.size() / 3; v += 4) {
        double lo = INFINITY, hi = -INFINITY; for (size_t k = v; k < v + 4; k++) { lo = jsMin(lo, m.positions[3 * k]); hi = jsMax(hi, m.positions[3 * k]); }
        if (jsMin(hi, q.s) - jsMax(lo, p.s) < 0.001) continue;
        MeshBuilder c4;
        for (size_t k = v; k < v + 4; k++) {
          const double u = (jsMax(p.s, jsMin(q.s, (double)m.positions[3 * k])) - p.s) / (q.s - p.s), z = m.positions[3 * k + 2];
          c4.positions.insert(c4.positions.end(), {(decltype(c4.positions)::value_type)(p.x + (q.x - p.x) * u - (p.nx + (q.nx - p.nx) * u) * z), (decltype(c4.positions)::value_type)(p.y + (q.y - p.y) * u + lift), (decltype(c4.positions)::value_type)(p.z + (q.z - p.z) * u - (p.nz + (q.nz - p.nz) * u) * z)});
        }
        c4.normals.assign(m.normals.begin() + 3 * v, m.normals.begin() + 3 * v + 12);
        c4.uvs.assign(m.uvs.begin() + 2 * v, m.uvs.begin() + 2 * v + 8);
        c4.colors.assign(m.colors.begin() + 4 * v, m.colors.begin() + 4 * v + 16);
        for (uint32_t ix : m.indices) if (ix >= v && ix < v + 4) c4.indices.push_back(ix - (uint32_t)v);
        append(o, c4);
      }
    }
  };
  const auto carriage = [&](const PackedEdge& e, const std::vector<Frame>& f) {
    if (!DECK_ROADS || e.width < DECK_ROAD_WIDE || f.size() < 2) return false;
    std::vector<CityPoint> pts; std::vector<double> hs;
    for (const Frame& q : f) { pts.push_back({q.x, q.z}); hs.push_back(q.y); }
    const auto lay = [&](MeshBuilder& o, MeshBuilder& b, double lift) {
      for (size_t i = 0; i < b.positions.size(); i += 3) b.positions[i + 1] = lineLevel(pts, hs, b.positions[i], b.positions[i + 2]) + lift;
      const uint32_t n0 = (uint32_t)(o.positions.size() / 3);
      o.positions.insert(o.positions.end(), b.positions.begin(), b.positions.end());
      o.normals.insert(o.normals.end(), b.normals.begin(), b.normals.end());
      o.uvs.insert(o.uvs.end(), b.uvs.begin(), b.uvs.end());
      o.colors.insert(o.colors.end(), b.colors.begin(), b.colors.end());
      for (uint32_t ix : b.indices) o.indices.push_back(ix + n0);
    };
    // Flat across and straight from point to point, as the rider and the cars go (and as the old strip lay): no overlap at a bend, nothing past the ends.
    MeshBuilder b; const double road = e.width / 2;
    if (DECK_ROAD_EXACT) {
      for (size_t i = 1; i < f.size(); i++) {
        const Frame &p = f[i - 1], &q = f[i]; if (q.s - p.s < 0.02) continue;
        auto at = [&](const Frame& g, double o) { return V3{g.x + g.nx * o, g.y + DECK_ROAD_LIFT, g.z + g.nz * o}; };
        b.quad({at(p, -road), at(p, road), at(q, road), at(q, -road)}, {0, 1, 0}, {V2{road, p.s}, V2{-road, p.s}, V2{-road, q.s}, V2{road, q.s}}, {0.5, 0.5, 0.5}, road);
      }
      subdivideSteps(b, LID_TOP_EDGE); append(lidRoads.getOrAdd(drawnSurface(e)), b);
      for (bool last : {false, true}) {   // the run's two ends, u = into the run
        const Frame& g = last ? f.back() : f.front(); const Frame& h = last ? f[f.size() - 2] : f[1];
        const double d = jsOr1(jsHypot({h.x - g.x, h.z - g.z}));
        deckEnds.push_back({(double)e.id, g.x, g.y, g.z, g.nx, g.nz, g.s, (h.x - g.x) / d, (h.z - g.z) / d, road, drawnSurface(e)});
      }
    } else { quadStrip(b, pts, e.width, 0, {0.5, 0.5, 0.5}, nullptr, true); subdivideSteps(b, LID_TOP_EDGE); lay(lidRoads.getOrAdd(drawnSurface(e)), b, DECK_ROAD_LIFT); }
    if (e.surface == "cobblestone" || e.surface == "sett") return true;
    MeshBuilder m;
    // (lines are drawn along a straight run, x = metres along, z = across, and bent onto the road below)
    const std::vector<CityPoint> line = DECK_ROAD_EXACT ? std::vector<CityPoint>{{0, 0}, {f.back().s, 0}} : pts;
    if (c.region["centreLine"].type == Json::Str && c.region["centreLine"].s == "doubleYellow") {
      if (!e.oneway) for (double side : {-1.0, 1.0}) dashedLine(m, line, side * 0.1, 0, 0.1, 1, 1, YELLOW);
      for (double side : {-1.0, 1.0}) dashedLine(m, line, side * (e.width / 2 - 0.5), 0, 0.10, 1, 1);
    } else dashedLine(m, line, 0, 0, 0.12, 3, 9);
    if (e.width >= DECK_LANES_WIDE) for (double side : {-1.0, 1.0}) dashedLine(m, line, side * e.width / 4, 0, 0.12, 3, 9);
    if (DECK_ROAD_EXACT) bend(deckMarks, m, f, DECK_MARK_LIFT); else lay(deckMarks, m, DECK_MARK_LIFT);
    return true;
  };
  const std::string ground = pkgGround(c);
  const double riverDrop = c.region["riverDrop"].num(0);
  if (const auto* edges = c.edgesIn.find(k)) for (const PackedEdge& e : *edges) {
    if (!c.raisedIds.has(e.id) || e.authored) continue;
    LidOutline* lid = LID_TOP_GROUND && e.heights && e.kind != "steps" ? lidUnder(c, e) : nullptr;
    const bool flush = !lid && paris && LID_TOP_GROUND && e.ramp && !e.bridge && !e.foot && e.heights && e.kind != "steps" && LID_FLUSH_RAMPS && c.flushRamp(e, true);
    if (lid || flush) {
      const std::vector<CityPoint> pts = pts2(e.points);
      const std::string drawn = drawnSurface(e);
      MeshBuilder b;
      quadStrip(b, pts, e.width, 0, {0.5, 0.5, 0.5}, nullptr, true);
      subdivideSteps(b, LID_TOP_EDGE);
      for (size_t i = 0; i < b.positions.size(); i += 3) b.positions[i + 1] = (lid ? lidLevel(c, *lid, b.positions[i], b.positions[i + 2]) : lineLevel(pts, *e.heights, b.positions[i], b.positions[i + 2])) + LID_ROAD_LIFT;
      MeshBuilder& o = lidRoads.getOrAdd(drawn);
      const uint32_t n0 = (uint32_t)(o.positions.size() / 3);
      o.positions.insert(o.positions.end(), b.positions.begin(), b.positions.end());
      o.normals.insert(o.normals.end(), b.normals.begin(), b.normals.end());
      o.uvs.insert(o.uvs.end(), b.uvs.begin(), b.uvs.end());
      o.colors.insert(o.colors.end(), b.colors.begin(), b.colors.end());
      for (uint32_t ix : b.indices) o.indices.push_back(ix + n0);
      continue;
    }
    if (steeperThanWall(e)) continue;
    if (DECK_ROADS && e.foot && e.crossing && e.heights && e.points.size() >= 4) {   // (port) a crossing on a deck
      const std::vector<CityPoint> pts = pts2(e.points);
      MeshBuilder m; zebra(m, pts, jsMax(2.2, jsMin(4, e.width)));
      for (size_t i = 0; i < m.positions.size(); i += 3) m.positions[i + 1] = lineLevel(pts, *e.heights, m.positions[i], m.positions[i + 2]) + DECK_MARK_LIFT;
      const uint32_t n0 = (uint32_t)(deckMarks.positions.size() / 3);
      deckMarks.positions.insert(deckMarks.positions.end(), m.positions.begin(), m.positions.end());
      deckMarks.normals.insert(deckMarks.normals.end(), m.normals.begin(), m.normals.end());
      deckMarks.uvs.insert(deckMarks.uvs.end(), m.uvs.begin(), m.uvs.end());
      deckMarks.colors.insert(deckMarks.colors.end(), m.colors.begin(), m.colors.end());
      for (uint32_t ix : m.indices) deckMarks.indices.push_back(ix + n0);
    }
    const double wide = paris && e.ramp ? c.bridgeWidthAt(e) : 0;
    // (coveredDecks is empty without landmarks: outsideCovers(e) is [e])
    // city.ts:6368: a way a hand-built model draws is still drawn where it runs on outside the model's footprint
    std::vector<PackedEdge> outside;
    std::vector<const PackedEdge*> parts{&e};
    if (c.coveredDecks.has(e.id) && c.outsideCovers) { outside = c.outsideCovers(e); parts.clear(); for (const PackedEdge& q : outside) parts.push_back(&q); }
    for (const PackedEdge* part0 : parts) {
      PackedEdge part = *part0;
      if (wide > part0->width) part.width = wide;
      if (!paris && footb::mine(part) && c.structured(e)) part.walkStyle.clear();   // (its mapped outline draws it)
      if (!paris && part.foot && part.bridge && part.walkStyle.empty() && !c.structured(e)) part.walkStyle = footb::kindOf(part, near9, [&](double x, double z) { for (const WaterBody& w : c.water) if (footb::inFlat(w.ring, x, z)) { bool dry = false; for (const Flat& h : w.holes) dry = dry || footb::inFlat(h, x, z); if (!dry) return true; } return false; });   // (port) G11, G12
      if (footb::mine(part)) part.paint = footb::goesOn(part, near9);
      std::optional<double> dw; if (const double* w = c.deckWalk.find(e.id)) dw = *w;
      bool elevated = false;
      if (e.name) if (const Json& ew = c.region["elevatedWalks"]; ew.type == Json::Arr) for (const Json& w : ew.a) if (w["name"].type == Json::Str && w["name"].s == *e.name) { elevated = true; break; }
      std::function<bool(double, double, double)> overRail;
      if (paris && c.overTracks(e)) overRail = trackAt;
      Pred3 gs = !paris ? Pred3() : e.foot ? footClear(e.id) : onGroundStreet;
      deck(decks, part, terrain, dw, riverDrop, e.bridge && c.structured(e), elevated, underDeck(e.id), besideOf(e.id), carriageOf(e.id), overRail,
           paris ? &PARIS_DECK : nullptr, gs, carriage);
    }
  }
  const std::string rc = c.region["elevatedRailColour"].type == Json::Str ? c.region["elevatedRailColour"].s : std::string("#000000");
  const auto railColour = hexRgb(rc);
  const Rect railRect{dtx * City::TILE, dtz * City::TILE, (dtx + 1) * City::TILE, (dtz + 1) * City::TILE};
  std::vector<std::vector<XZ>> leaps;
  ParisRail pv{&c.viaductStations, &leaps, nullptr};
  static const std::vector<PackedRail> noRails;
  const std::vector<PackedRail>* tileRails = c.railsIn.find(k);
  if (!tileRails) tileRails = &noRails;
  if (paris) {
    for (auto& kv : c.railLeaps) leaps.push_back(kv.second);
    for (auto& kv : c.outlines) leaps.push_back(kv.second.ring);
    pv.twins = tileRails;
  }
  for (const PackedRail& r : *tileRails) railDeck(decks, r, terrain, {railColour[0], railColour[1], railColour[2]}, &railRect, paris ? &pv : nullptr);
  if (DECK_WEDGES) for (const DeckEnd& a : deckEnds) for (const PackedEdge* o : near9) {
    if (!c.raisedIds.has(o->id) || o->authored || !o->heights || o->width < DECK_ROAD_WIDE || (double)o->id < a.id) continue;
    const std::vector<XZ> op = unpackPoints(o->points);
    if (op.size() < 2 || o->heights->size() != op.size()) continue;
    for (bool last : {false, true}) {
      const size_t i = last ? op.size() - 1 : 0, j = last ? op.size() - 2 : 1;
      if (std::fabs(op[i].x - a.x) > 0.05 || std::fabs(op[i].z - a.z) > 0.05 || std::fabs((*o->heights)[i] - a.y) > DECK_WEDGE_STEP) continue;
      const double d = jsOr1(jsHypot({op[j].x - op[i].x, op[j].z - op[i].z})), bx = (op[j].x - op[i].x) / d, bz = (op[j].z - op[i].z) / d;
      if (a.ux * bx + a.uz * bz > -std::cos(DECK_WEDGE_TURN * M_PI / 180)) continue;   // (a fork or a hairpin: the two overlap)
      if ((double)o->id == a.id && std::make_pair(a.ux, a.uz) >= std::make_pair(bx, bz)) continue;   // (two pieces of one way: once)
      const double ox = -(a.ux + bx), oz = -(a.uz + bz);   // the outer side of the bend
      if (std::hypot(ox, oz) < 0.02) continue;
      auto corner = [&](double ux, double uz, double half) { const double w = -uz * ox + ux * oz < 0 ? -half : half; return V3{a.x - uz * w, a.y + DECK_ROAD_LIFT - DECK_WEDGE_DROP, a.z + ux * w}; };
      const V3 n = {a.x, a.y + DECK_ROAD_LIFT - DECK_WEDGE_DROP, a.z}, p = corner(a.ux, a.uz, a.half), q = corner(bx, bz, o->width / 2);
      auto uv = [&](const V3& v) { const double dx = v[0] - a.x, dz = v[2] - a.z; return V2{-(dx * a.nx + dz * a.nz), a.s - dx * a.nz + dz * a.nx}; };
      MeshBuilder m; m.quad({n, p, q, q}, {0, 1, 0}, {uv(n), uv(p), uv(q), uv(q)}, {0.5, 0.5, 0.5}, a.half);
      append(lidRoads.getOrAdd(a.drawn), m);
    }
  }
  for (auto& kv : lidRoads) {
    if (kv.second.indices.size() / 3 == 0) continue;
    T.push("lidroad:" + kv.first + ":" + k, GROUP::road, kv.first == ground ? "road:" + kv.first : "road:" + kv.first + ":layer:carriage", std::move(kv.second));
  }
  if (deckMarks.indices.size() / 3 > 0 && !c.off.count("roads")) T.push("markings:deck:" + k, GROUP::road, "cartoonStatic", std::move(deckMarks));
  if (decks.indices.size() / 3 > 0) T.push("decks:" + k, GROUP::building, "cartoonDeck", std::move(decks));
}

}  // namespace geo
