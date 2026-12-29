// paris_gallery_rows.hpp — where the covered walks of geo/gallery.hpp stand (port only). OSM has raised building parts for some blocks of the rue de Rivoli and none for the rest,
// the rue de Castiglione or the gardens of the Palais-Royal: ROWS gives every such front as a line (paris-centre's metres, fitted to the footprints' outer walls).
//   cutOf()      a grounded building on a row: its footprint without the walk, for the storeys under the arches' foot; the storeys above keep the whole one
//   buildRows()  the walks of one tile, by the pieces whose middle is in it
#pragma once
#include <memory>
#include <optional>
#include "../arcades.hpp"
#include "../buildings.hpp"
#include "../gallery.hpp"
#include "../hand_looks.hpp"
#include "../polygon_clipping.hpp"
#include "../projection.hpp"

namespace geo {
namespace walks {

struct RowT { Kind kind; double raise, depth; bool endWalls; std::vector<XZ> pts; };   // pts: the street lies on the side (dz, -dx) of each stretch; raise: from the buildings' foot to the first storey over the walk
inline const std::vector<RowT>& rowTable() {
  static const std::vector<RowT> T = {
    {Kind::RIVOLI, 8, 3.55, true, {{-565.70, 654.20}, {-509.90, 626.80}}},
    {Kind::RIVOLI, 8, 3.55, true, {{-500.95, 622.30}, {-440.37, 592.47}}},
    {Kind::RIVOLI, 8, 4.0, true, {{-429.17, 586.93}, {-351.08, 548.43}, {-313.64, 605.27}}},                       // … rue de Castiglione, west side
    {Kind::RIVOLI, 8, 4.0, true, {{-308.05, 613.83}, {-264.25, 680.31}}},
    {Kind::RIVOLI, 8, 4.0, true, {{-293.12, 595.20}, {-330.69, 538.50}, {-198.23, 473.25}}},                       // east side …
    {Kind::RIVOLI, 8, 4.0, true, {{-245.63, 667.43}, {-287.71, 603.50}}},
    {Kind::RIVOLI, 8, 4.0, true, {{-189.26, 468.81}, {-139.52, 444.43}}},
    {Kind::RIVOLI, 8, 4.0, true, {{-129.99, 439.72}, {-49.53, 399.98}}},
    {Kind::RIVOLI, 8, 3.55, true, {{-39.09, 394.94}, {-7.83, 379.53}, {2.31, 400.35}, {15.69, 393.69}, {43.12, 449.77}}},   // place and rue des Pyramides
    {Kind::RIVOLI, 8, 3.55, true, {{54.52, 442.06}, {42.04, 420.00}, {26.60, 388.41}, {40.24, 381.70}, {29.85, 361.07}, {123.75, 314.78}}},
    {Kind::RIVOLI, 8, 3.55, true, {{144.20, 304.57}, {232.97, 260.97}}},
    {Kind::RIVOLI, 8, 3.55, true, {{252.99, 251.13}, {303.43, 226.35}, {317.50, 263.45}}},
    {Kind::RIVOLI, 8, 3.55, true, {{393.49, 234.14}, {376.96, 190.24}, {513.52, 123.09}}},
    {Kind::RIVOLI, 8, 3.55, true, {{535.62, 112.19}, {552.61, 103.77}}},
    {Kind::RIVOLI, 8, 3.55, true, {{584.23, 88.21}, {639.70, 60.93}}},
    {Kind::PALAIS, 12, 4.2, false, {{345.19, 408.96}, {418.06, 624.21}, {506.57, 592.00}, {433.17, 384.81}}},
  };
  return T;
}

enum class Joint { END, OUTER, INNER, STRAIGHT };
/** one straight stretch of a row, in the city's own metres */
struct Leg {
  const RowT* row = nullptr; Frame f; double len = 0, depth = 0; Joint j0 = Joint::END, j1 = Joint::END; double x0, x1, z0, z1;
  bool behind(double x, double z) const { const double t = (x - f.ax) * f.ux + (z - f.az) * f.uz, d = (x - f.ax) * f.nx + (z - f.az) * f.nz; return t > -0.5 && t < len + 0.5 && d < -2.2 && d > -depth - 1; }
  bool near(double ax, double az, double bx, double bz, double m) const { return bx > x0 - m && ax < x1 + m && bz > z0 - m && az < z1 + m; }
};
/** the stretches, for a city with this origin (`table`: the origin the table is in) */
inline std::vector<Leg> legsFor(const LatLon& table, const LatLon& here) {
  const Projection from(table), to(here); std::vector<Leg> out;
  for (const RowT& r : rowTable()) {
    std::vector<XZ> p; for (const XZ& q : r.pts) { const Point w = to.toLocal(from.toLatLon({q.x, q.z})); p.push_back({w.x, w.z}); }
    const auto dir = [&](size_t i) { const double dx = p[i + 1].x - p[i].x, dz = p[i + 1].z - p[i].z, l = std::hypot(dx, dz); return XZ{dx / l, dz / l}; };
    const auto joint = [&](size_t i) { const XZ a = dir(i - 1), b = dir(i); const double c = a.x * b.x + a.z * b.z, s = a.x * b.z - a.z * b.x; return c > 0.95 ? Joint::STRAIGHT : s > 0 ? Joint::OUTER : Joint::INNER; };   // (the street on the right hand: a turn to the left goes round the block)
    for (size_t i = 0; i + 1 < p.size(); i++) {
      const XZ u = dir(i); Leg l; l.row = &r; l.depth = r.depth; l.len = std::hypot(p[i + 1].x - p[i].x, p[i + 1].z - p[i].z); l.f = {p[i].x, p[i].z, u.x, u.z, u.z, -u.x};
      l.j0 = i ? joint(i) : Joint::END; l.j1 = i + 2 < p.size() ? joint(i + 1) : Joint::END;
      l.x0 = std::min(p[i].x, p[i + 1].x); l.x1 = std::max(p[i].x, p[i + 1].x); l.z0 = std::min(p[i].z, p[i + 1].z); l.z1 = std::max(p[i].z, p[i + 1].z); out.push_back(l);
    }
  }
  return out;
}
/** paris-centre's origin (its index.json) */
constexpr double PARIS_LAT = 48.8605, PARIS_LON = 2.332;
/** the legs of the city that is open (hand_looks.hpp's projection; none elsewhere than in Paris) */
inline const std::vector<Leg>& legs() {
  static const std::vector<Leg> none; if (!handProj) return none;
  static const std::vector<Leg> L = [] { std::vector<Leg> l; if (handProj && std::fabs(handProj->origin.lat - PARIS_LAT) < 0.3 && std::fabs(handProj->origin.lon - PARIS_LON) < 0.5) l = legsFor({PARIS_LAT, PARIS_LON}, handProj->origin); return l; }();
  return L;
}
/** the height of a row's first storey over its walk: one for the whole stretch, whatever the houses' own feet */
template <class H> inline double topOf(const Leg& l, H&& heightAt) {
  double s = 0; const int n = std::max(2, (int)std::ceil(l.len / 12)); for (int i = 0; i <= n; i++) { const V3 p = l.f.P(l.len * i / n, -0.5, 0); s += heightAt(p[0], p[2]); }
  return s / (n + 1) + 0.16 + l.row->raise;
}

struct Cut { Ring inner; double raise = 0; std::vector<const Leg*> legs; };
/** a grounded building whose wall stands on a row */
template <class H> inline std::optional<Cut> cutOf(const Ring& ring, double baseY, H&& heightAt) {
  const auto& L = legs(); if (L.empty() || ring.size() < 3) return std::nullopt;
  double x0 = INFINITY, x1 = -INFINITY, z0 = INFINITY, z1 = -INFINITY, area = 0;
  for (size_t i = 0; i < ring.size(); i++) { const P2 &p = ring[i], &q = ring[(i + 1) % ring.size()]; x0 = std::min(x0, p.x); x1 = std::max(x1, p.x); z0 = std::min(z0, p.z); z1 = std::max(z1, p.z); area += p.x * q.z - q.x * p.z; }
  Cut c; pc::MultiPolygon cuts; double top = 0;
  for (const Leg& l : L) {
    if (!l.near(x0, z0, x1, z1, 1)) continue;
    double on = 0; const Frame& f = l.f;
    for (size_t i = 0; i < ring.size(); i++) {
      const P2 &p = ring[i], &q = ring[(i + 1) % ring.size()]; const auto t = [&](const P2& w) { return (w.x - f.ax) * f.ux + (w.z - f.az) * f.uz; }; const auto d = [&](const P2& w) { return (w.x - f.ax) * f.nx + (w.z - f.az) * f.nz; };
      if (std::fabs(d(p)) > 0.7 || std::fabs(d(q)) > 0.7) continue;
      on += std::max(0.0, std::min(std::max(t(p), t(q)), l.len) - std::max(std::min(t(p), t(q)), 0.0));
    }
    if (on < 1) continue;
    const auto past = [&](Joint j) { return j == Joint::INNER ? l.depth : j == Joint::STRAIGHT ? 0.05 : l.row->endWalls || j == Joint::OUTER ? 1.0 : -0.3; };
    const double a = -past(l.j0), b = l.len + past(l.j1); const auto P = [&](double t, double d) { const V3 v = f.P(t, d, 0); return std::array<double, 2>{v[0], v[2]}; };
    pc::MultiPolygon m{{{P(a, 1), P(b, 1), P(b, -l.depth), P(a, -l.depth), P(a, 1)}}}; cuts.push_back(m[0]); c.legs.push_back(&l); top = topOf(l, heightAt);
  }
  if (c.legs.empty()) return std::nullopt;
  pc::Ring r0; for (const P2& p : ring) r0.push_back({p.x, p.z}); r0.push_back(r0[0]);
  pc::MultiPolygon rest{{r0}}; for (const auto& k : cuts) rest = pc::difference(rest, {pc::MultiPolygon{k}});
  double best = 0;
  for (const auto& poly : rest) { if (poly.empty()) continue; double s = 0; const auto& r = poly[0]; for (size_t i = 0; i + 1 < r.size(); i++) s += r[i][0] * r[i + 1][1] - r[i + 1][0] * r[i][1];
    if (std::fabs(s) <= best) continue; best = std::fabs(s); c.inner.clear(); for (size_t i = 0; i + 1 < r.size(); i++) c.inner.push_back({r[i][0], r[i][1]}); if ((s > 0) != (area > 0)) std::reverse(c.inner.begin(), c.inner.end()); }
  if (c.inner.size() < 3 || best < 12) return std::nullopt;
  c.raise = top - baseY; return c;
}

/** OSM's raised strip over a walk: its lowest storey starts where the arches' wall ends, or its own soffit would hang under the ceiling */
template <class H> inline void seatStrip(FacadePlan& plan, const Ring& ring, double baseY, H&& heightAt) {
  if (plan.storeys.empty() || plan.storeys[0].y0 < 2) return;
  for (const Leg& l : legs()) for (size_t i = 0; i < ring.size(); i++) {
    const P2 &p = ring[i], &q = ring[(i + 1) % ring.size()]; if (!l.near(std::min(p.x, q.x), std::min(p.z, q.z), std::max(p.x, q.x), std::max(p.z, q.z), 1)) continue; const double w = std::hypot(q.x - p.x, q.z - p.z), mx = (p.x + q.x) / 2 - l.f.ax, mz = (p.z + q.z) / 2 - l.f.az, t = mx * l.f.ux + mz * l.f.uz;
    if (w < 1.5 || std::fabs(mx * l.f.nx + mz * l.f.nz) > 0.9 || t < 0 || t > l.len) continue;
    const double y = topOf(l, heightAt) - baseY; if (y > 2 && y < plan.storeys[0].y1 - 0.4) plan.storeys[0].y0 = y; return;
  }
}

/** the building in two: the storeys under the arches on the cut footprint, those above on the whole. The storey line nearest the walk's height moves onto it. */
struct Halves { FacadePlan low, high; };
inline Halves halve(const FacadePlan& plan, double raise) {
  Halves h; FacadePlan p = plan; if (p.storeys.size() < 2) { Storey s = p.storeys.empty() ? Storey{} : p.storeys.back(); s.y0 = p.height; s.y1 = p.height + 3; s.kind = "typical"; p.storeys.push_back(s); p.height += 3; }
  size_t k = 1; for (size_t i = 1; i < p.storeys.size(); i++) if (std::fabs(p.storeys[i].y0 - raise) < std::fabs(p.storeys[k].y0 - raise)) k = i;
  const double y = p.storeys[k].y0, top = std::max(p.height, raise + 2.7 * (double)(p.storeys.size() - k)), lo = raise / y, hi = (top - raise) / std::max(0.1, p.height - y);
  for (size_t i = 0; i < p.storeys.size(); i++) { Storey& s = p.storeys[i]; const auto m = [&](double v) { return v <= y + 1e-6 ? v * lo : raise + (v - y) * hi; }; s.y0 = m(s.y0); s.y1 = m(s.y1); }
  p.height = top; h.low = p; h.high = p; h.low.storeys.resize(k); h.low.height = raise; h.low.levels = (double)k; h.high.storeys.erase(h.high.storeys.begin(), h.high.storeys.begin() + (long)k); h.high.shops = nullptr;
  if (h.low.dress) h.low.dress->parapet = 0;
  h.low.hasBalconyAt = [](int) { return false; };
  return h;
}
/** the shops of the row's wall, moved in to the back of the walk */
inline std::shared_ptr<const shop_wish::Front> shopsIn(const std::shared_ptr<const shop_wish::Front>& s, const Cut& c) {
  if (!s) return s; auto r = std::make_shared<shop_wish::Front>(*s);
  for (auto& q : r->shops) for (const Leg* l : c.legs) { const Frame& f = l->f; const double t = (q.x - f.ax) * f.ux + (q.z - f.az) * f.uz, d = (q.x - f.ax) * f.nx + (q.z - f.az) * f.nz;
    if (q.nx * f.nx + q.nz * f.nz > 0.98 && std::fabs(d) < 1 && t > -1 && t < l->len + 1) { q.x -= f.nx * (l->depth + d); q.z -= f.nz * (l->depth + d); break; } }
  return r;
}
/** a front at the back of a walk: a street's, without room for an awning */
inline void under(StreetFacing& s) { s.alley = false; s.rate = 0; s.pavement = 0.3; s.corner = std::nullopt; }
/** the same for a house that stands behind a raised strip of its own (OSM's building parts): its wall is the back of the walk as it is */
inline bool standsBehind(const Ring& ring) {
  for (const Leg& l : legs()) for (size_t i = 0; i < ring.size(); i++) { const P2 &p = ring[i], &q = ring[(i + 1) % ring.size()]; if (!l.near(std::min(p.x, q.x), std::min(p.z, q.z), std::max(p.x, q.x), std::max(p.z, q.z), 5)) continue; if (l.behind((p.x + q.x) / 2, (p.z + q.z) / 2)) return true; }
  return false;
}
inline FacesStreetFn behindStrip(const FacesStreetFn& of, const Ring& ring) {
  if (!of || !standsBehind(ring)) return of;
  return [of, ring](int i) -> std::optional<StreetFacing> { auto s = of(i); const P2 &p = ring[(size_t)i], &q = ring[((size_t)i + 1) % ring.size()]; const double mx = (p.x + q.x) / 2, mz = (p.z + q.z) / 2, w = std::hypot(q.x - p.x, q.z - p.z);
    if (w > 0.4) for (const Leg& l : legs()) if (l.behind(mx, mz) && std::fabs((q.x - p.x) * l.f.ux + (q.z - p.z) * l.f.uz) / w > 0.98) { if (!s) s.emplace(); under(*s); break; } return s; };
}
/** what each wall of the cut footprint looks on: the old wall's street, under the walk without room for an awning */
inline FacesStreetFn streetsIn(const FacesStreetFn& of, const Ring& ring, const Ring& inner) {
  if (!of) return of;
  return [of, ring, inner](int i) -> std::optional<StreetFacing> {
    const P2 a = inner[(size_t)i], b = inner[((size_t)i + 1) % inner.size()]; const double mx = (a.x + b.x) / 2, mz = (a.z + b.z) / 2, l = std::hypot(b.x - a.x, b.z - a.z); if (l < 1e-6) return std::nullopt;
    int at = -1; double best = 6; for (size_t j = 0; j < ring.size(); j++) { const P2 &p = ring[j], &q = ring[(j + 1) % ring.size()]; const double w = std::hypot(q.x - p.x, q.z - p.z); if (w < 0.2 || ((q.x - p.x) * (b.x - a.x) + (q.z - p.z) * (b.z - a.z)) / (w * l) < 0.98) continue;
      const double t = std::max(0.0, std::min(1.0, ((mx - p.x) * (q.x - p.x) + (mz - p.z) * (q.z - p.z)) / (w * w))), d = std::hypot(p.x + (q.x - p.x) * t - mx, p.z + (q.z - p.z) * t - mz); if (d < best) { best = d; at = (int)j; } }
    if (at < 0) return std::nullopt; auto s = of(at); if (best > 0.4) { if (!s) s.emplace(); under(*s); } return s;
  };
}

/** the lanterns' light under place des Vosges (its walk is the landmark's own mesh, which has no lamps to give): front lines, the light 2.4 m behind them */
inline void vosgesLights(std::vector<Light>& out, const std::function<bool(double, double)>& mine) {
  static const double L[4][4] = {{2371.15, -593.84, 2403.53, -467.40}, {2386.15, -597.99, 2507.55, -629.16}, {2511.19, -615.05, 2539.35, -501.09}, {2443.66, -467.42, 2543.80, -492.13}}; if (legs().empty()) return;
  static const Projection from(LatLon{PARIS_LAT, PARIS_LON}); static const Point C = handProj->toLocal(from.toLatLon({2455, -547}));
  for (const auto& l : L) { const Point a = handProj->toLocal(from.toLatLon({l[0], l[1]})), b = handProj->toLocal(from.toLatLon({l[2], l[3]})); const double w = std::hypot(b.x - a.x, b.z - a.z), ux = (b.x - a.x) / w, uz = (b.z - a.z) / w, s = (C.x - a.x) * uz - (C.z - a.z) * ux > 0 ? -1 : 1;
    for (double t = 3.4; t < w; t += 6.8) { const double x = a.x + ux * t + uz * s * 2.4, z = a.z + uz * t - ux * s * 2.4; if (!mine(x, z)) continue; out.push_back({x, z, 3.7, 3.2}); } }
}

/** the walks for the free rider (free_world.hpp's tile, on the worker): open under the houses up to the ceiling, the piers solid. The piers stand at their even spacing:
 *  where one was moved out of a way's path, the way itself is open anyhow. */
template <class Tile> inline void openFree(Tile& t, const arcades::Rect4& rect) {
  if (legs().empty()) return; using R = typename std::decay<decltype(t.rings[0])>::type; std::vector<R> more;
  const auto box = [](R& r) { r.x0 = r.z0 = 1e9f; r.x1 = r.z1 = -1e9f; for (size_t i = 0; i + 1 < r.pts.size(); i += 2) { r.x0 = std::min(r.x0, (float)r.pts[i]); r.x1 = std::max(r.x1, (float)r.pts[i]); r.z0 = std::min(r.z0, (float)r.pts[i + 1]); r.z1 = std::max(r.z1, (float)r.pts[i + 1]); } };
  for (R& r : t.rings) {
    if (r.water || r.low >= 1) continue; Ring w; for (size_t i = 0; i + 1 < r.pts.size(); i += 2) w.push_back({r.pts[i], r.pts[i + 1]});
    const auto c = cutOf(w, 0, [](double, double) { return 0.0; }); if (!c) continue;
    R up = r; up.low = c->legs[0]->row->kind == Kind::PALAIS ? 5.6 : c->legs[0]->row->raise - 0.4; if (up.low < r.high) more.push_back(std::move(up));
    r.pts.clear(); for (const P2& p : c->inner) { r.pts.push_back(p.x); r.pts.push_back(p.z); } box(r);
  }
  for (const Leg& l : legs()) {
    if (!l.near(rect.x0, rect.z0, rect.x1, rect.z1, 1)) continue; const Spec s = specOf(l.row->kind); const double D = s.pier, off = l.row->kind == Kind::PALAIS ? 0.3 : 0;
    const auto more0 = [&](Joint j) { return j == Joint::OUTER ? off : j == Joint::INNER ? -off : 0.0; }; const double e0 = more0(l.j0), len = l.len + e0 + more0(l.j1), c0 = l.j0 == Joint::STRAIGHT ? 0 : D / 2, c1 = len - (l.j1 == Joint::STRAIGHT ? 0 : D / 2); const int n = std::max(1, (int)std::lround((c1 - c0) / s.bay));
    for (int k = 0; k <= n; k++) { const double tc = c0 + (c1 - c0) * k / n - e0; const V3 m = l.f.P(tc, off - D / 2, 0); if (m[0] < rect.x0 || m[0] >= rect.x1 || m[2] < rect.z0 || m[2] >= rect.z1) continue;
      R p; p.high = l.row->raise; for (const auto& q : {DY{-D / 2, off}, DY{D / 2, off}, DY{D / 2, off - D}, DY{-D / 2, off - D}}) { const V3 w = l.f.P(tc + q[0], q[1], 0); p.pts.push_back(w[0]); p.pts.push_back(w[2]); } box(p); more.push_back(std::move(p)); }
  }
  for (R& r : more) t.rings.push_back(std::move(r));
}

struct RowStats { int bays = 0, piers = 0, slid = 0; };
/** the walks of one tile */
template <class H> inline RowStats buildRows(const std::function<MeshBuilder*(double, double)>& bodyAt, const std::function<MeshBuilder*(double, double)>& fineAt, std::vector<Light>& lights, const std::vector<const PackedEdge*>& edges, H&& heightAt, const arcades::Rect4& rect) {
  RowStats st; vosgesLights(lights, [&](double x, double z) { return x >= rect.x0 && x < rect.x1 && z >= rect.z0 && z < rect.z1; });
  for (const Leg& l : legs()) {
    if (!l.near(rect.x0, rect.z0, rect.x1, rect.z1, 6)) continue;
    const RowT& r = *l.row; const Spec s = specOf(r.kind); const bool palais = r.kind == Kind::PALAIS; const double off = palais ? 0.3 : 0, D = s.pier, base = topOf(l, heightAt) - r.raise, depth = l.depth + off;
    // the wall stands `off` before the old one: a turn round the block makes it longer, one into it shorter
    const double e0 = l.j0 == Joint::OUTER ? off : l.j0 == Joint::INNER ? -off : 0, e1 = l.j1 == Joint::OUTER ? off : l.j1 == Joint::INNER ? -off : 0; Frame f = l.f; const V3 o0 = f.P(-e0, off, 0); f.ax = o0[0]; f.az = o0[2]; const double len = l.len + e0 + e1;
    const double top = palais ? base + 6.2 : base + r.raise, crown = palais ? base + 5.2 : top - s.crown, yc = top - s.ceil;
    const auto mineXZ = [&](double x, double z) { return x >= rect.x0 && x < rect.x1 && z >= rect.z0 && z < rect.z1; };
    const Ground ground = [&](double t, double d) { const V3 p = f.P(t, d, 0); return heightAt(p[0], p[2]); };
    const Mine mine = [&](double t, double d) { const V3 p = f.P(t, d, 0); return mineXZ(p[0], p[2]); };
    const double c0 = l.j0 == Joint::STRAIGHT ? 0 : D / 2, c1 = len - (l.j1 == Joint::STRAIGHT ? 0 : D / 2); const int n = std::max(1, (int)std::lround((c1 - c0) / s.bay)); const double step = (c1 - c0) / n;
    // the piers: one that would stand in a way's path moves along (ways that run in the walk keep clear of them all by themselves)
    std::vector<std::array<double, 5>> seg; for (const PackedEdge* e : edges) { const std::vector<XZ> p = unpackPoints(e->points); const double clear = e->foot || e->passage ? 0.45 : e->width / 2 + 0.2;
      for (size_t i = 1; i < p.size(); i++) { if (!l.near(std::min(p[i - 1].x, p[i].x), std::min(p[i - 1].z, p[i].z), std::max(p[i - 1].x, p[i].x), std::max(p[i - 1].z, p[i].z), 4)) continue; const double w = std::hypot(p[i].x - p[i - 1].x, p[i].z - p[i - 1].z); if (w < 1e-6 || std::fabs((p[i].x - p[i - 1].x) * f.ux + (p[i].z - p[i - 1].z) * f.uz) / w > 0.9) continue; seg.push_back({p[i - 1].x, p[i - 1].z, p[i].x, p[i].z, clear}); } }
    const auto clear = [&](double tc) { double w = INFINITY; for (const auto& q : seg) for (const auto& z : {DY{0, -D / 2}, DY{-D / 2, 0}, DY{D / 2, 0}, DY{-D / 2, -D}, DY{D / 2, -D}}) { const V3 p = f.P(tc + z[0], z[1], 0); w = std::min(w, arcades::segDist(p[0], p[2], q[0], q[1], q[2], q[3]) - q[4]); } return w; };
    std::vector<Pier> piers; std::vector<double> mids;
    for (int k = 0; k <= n; k++) {
      double tc = c0 + k * step; mids.push_back(tc); const bool end = k == 0 || k == n;
      if (!end && clear(tc) < 0) { double to = tc; for (double z = 0.15; z <= step * 0.45 && to == tc; z += 0.15) for (double sg : {-1.0, 1.0}) if (clear(tc + sg * z) >= 0) { to = tc + sg * z; break; } if (to != tc && mine(tc, -D / 2)) st.slid++; tc = to; }
      Pier p{tc - D / 2, tc + D / 2};
      if (k == 0) { p.draw = l.j0 == Joint::END || l.j0 == Joint::INNER; p.closeL = true; if (l.j0 == Joint::INNER) p.t0 -= D; }
      if (k == n) { p.closeR = true; if (l.j1 == Joint::INNER) p.t1 += D; }
      piers.push_back(p); if (p.draw && mine(tc, -D / 2)) st.piers++;
    }
    const double hs = (step - D) / 2, floor = base, rise = std::max(0.4, std::min(hs * s.rise, crown - floor - s.minImpost)), impost = crown - rise;
    // (each piece goes to the mesh of the square it stands in)
    const auto piece = [&](double t0, double t1, auto&& draw) { const double tm = (t0 + t1) / 2; if (!mine(tm, -D / 2)) return; const V3 p = f.P(tm, -D / 2, 0); const Out o{bodyAt(p[0], p[2]), fineAt(p[0], p[2]), &lights}; const size_t a0 = o.body->vertexCount(), b0 = o.fine->vertexCount(); draw(o); nightLight(*o.body, a0, f, palais ? 0.55 : GAL_NIGHT_OUT); if (o.fine != o.body) nightLight(*o.fine, b0, f, palais ? 0.55 : GAL_NIGHT_OUT); };
    for (int k = 0; k <= n; k++) piece(piers[(size_t)k].t0, piers[(size_t)k].t1, [&](const Out& o) { archWall(o, f, s, {piers[(size_t)k]}, D, impost, rise, top, yc, ground, mine); if (palais) palaisPilaster(o, f, s, mids[(size_t)k], base, ground(mids[(size_t)k], 0)); if (palais) palaisUrn(o, f, s, mids[(size_t)k], base); });
    const double m0 = l.j0 == Joint::OUTER ? 1 : l.j0 == Joint::INNER ? -1 : r.endWalls ? 1 : 0, m1 = l.j1 == Joint::OUTER ? 1 : l.j1 == Joint::INNER ? -1 : r.endWalls ? 1 : 0;
    const double in0 = l.j0 == Joint::OUTER ? depth : -1e9, open1 = l.j1 == Joint::OUTER ? len - depth : 1e9;   // (round an outer corner the first stretch has the corner's square, round an inner one its floor runs on)
    for (int k = 0; k < n; k++) piece(mids[(size_t)k], mids[(size_t)k + 1], [&](const Out& o) {
      std::vector<Pier> two{piers[(size_t)k], piers[(size_t)k + 1]}; two[0].draw = two[1].draw = false; archWall(o, f, s, two, D, impost, rise, top, yc, ground, [](double, double) { return true; });
      double a = mids[(size_t)k], b = mids[(size_t)k + 1]; const double wa = k ? a : 0, wb = k + 1 < n ? b : len; const double lo = std::max(k ? a : 0.0, in0), hi = k + 1 < n ? b : len;
      const bool beam = (lo == a && k > 0 && a < open1 + 0.2) || (k == 0 && l.j0 == Joint::INNER) || lo == in0;
      if (hi - lo > 0.3) interior(o, f, s, lo, hi, D, depth, yc, ground, beam, k + 1 < n && b < open1 + 0.2, hi - lo > step * 0.6, k % 2 == 0, k, open1);
      if (k + 1 == n && l.j1 == Joint::INNER) interior(o, f, s, len, len + depth, 0, depth, yc, ground, true, false, true, true, 0);
      if (palais) { palaisBay(o, f, s, wa, wb, top, base, k); palaisTop(o, f, s, wa, wb, base, k ? 1e-9 : m0, k + 1 < n ? 1e-9 : m1);
        Pen b2{o.body, &f, s.stone, tagOf("ashlar")}; b2.flat(wa, wb, -depth - 0.1, 0.02, base + PT.top - 0.06, 1); if (k == 0 && l.j0 == Joint::END) b2.side(0, -depth, 0, yc, base + PT.top, -1); if (k + 1 == n && l.j1 == Joint::END) b2.side(len, -depth, 0, yc, base + PT.top, 1); }
      else rivoliBalcony(o, f, s, wa, wb, top, k ? 1e-9 : m0, k + 1 < n ? 1e-9 : m1);
      st.bays++;
    });
    // the ends: an arch across the walk
    for (int e = 0; e < 2; e++) {
      if ((e ? l.j1 : l.j0) != Joint::END || !r.endWalls) continue; const V3 c = f.P(e ? len : 0, 0, 0); if (!mineXZ(c[0], c[2])) continue;
      const Frame q{c[0], c[2], -f.nx, -f.nz, (e ? 1 : -1) * f.ux, (e ? 1 : -1) * f.uz}; const Out o{bodyAt(c[0], c[2]), fineAt(c[0], c[2]), &lights}; const size_t a0 = o.body->vertexCount(), b0 = o.fine->vertexCount(); const double rsp = 0.32, h2 = (depth - rsp - D) / 2, r2 = std::min(h2 * s.rise, rise);
      const Ground g2 = [&](double t, double d) { const V3 p = q.P(t, d, 0); return heightAt(p[0], p[2]); };
      archWall(o, q, s, {{0, D, false}, {depth - rsp, depth + 0.05, true}}, D, impost, r2, top, yc, g2, [](double, double) { return true; });
      rivoliBalcony(o, q, s, 0, depth, top, 1, 0); nightLight(*o.body, a0, q); if (o.fine != o.body) nightLight(*o.fine, b0, q);
    }
  }
  return st;
}

/** a front the TS finder made of a raised strip that stands on a row: drawn above already */
inline bool onRow(const arcades::ArcadeFront& a) {
  const double mx = (a.a.x + a.b.x) / 2, mz = (a.a.z + a.b.z) / 2;
  for (const Leg& l : legs()) { const double t = (mx - l.f.ax) * l.f.ux + (mz - l.f.az) * l.f.uz, d = (mx - l.f.ax) * l.f.nx + (mz - l.f.az) * l.f.nz; if (t > -3 && t < l.len + 3 && d > -l.depth - 1 && d < 2) return true; }
  return false;
}

}  // namespace walks
}  // namespace geo
