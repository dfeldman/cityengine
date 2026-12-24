// foot_low.hpp — (port only) footbridges brought down to their banks. OSM gives a footbridge only a `layer`; the bake guessed 3.4 m a layer from it. foot_low_data.hpp holds the
// profile each such way should have (rule and hand table: tests/foot_low_make.cpp, data/bridges-sf.txt, tools/foot-low.sh). ONE function, bend(), puts it on a line of points; it runs on
// every tile as it is read (city_data.hpp readKeys: the drawn deck, the map graph, walkers, the free rider's ground) and on the ride graph as it loads (ridebin.hpp loadRide).
// A way whose length or baked heights are not those of the table is left alone: after a new bake the table is stale, not harmful.
#pragma once
#include <algorithm>
#include <cmath>
#include <cstdio>
#include <cstdlib>
#include <cstring>
#include <set>
#include <string>
#include <unordered_map>
#include <vector>
#include "tile.hpp"
#include "graph.hpp"
#include "stairs.hpp"
#include "foot_low_data.hpp"
namespace geo {
namespace footlow {
TUNE(bool, ON, true); TUNE(double, SAME, 0.12); TUNE(double, CUT, 10); TUNE(double, LOOSE, 2.5); TUNE(double, BLEND, 8);   // m: so near must the baked length and heights be to the table's; CUT: by so much may a ride edge stop short of the way's end; LOOSE: its baked heights may differ so much (they are smoothed); BLEND: junctions
struct Row { bool flat = false; double len = 0, h0 = 0, h1 = 0, x0 = 0, z0 = 0, x1 = 0, z1 = 0, width = 0; std::string kind, rail; std::vector<double> s, y;
  double at(double d) const { size_t i = 1; while (i + 1 < s.size() && s[i] < d) i++; const double t = jsMax(0, jsMin(1, (d - s[i - 1]) / jsMax(1e-6, s[i] - s[i - 1]))); return y[i - 1] + (y[i] - y[i - 1]) * t; } };
using Table = std::unordered_map<long long, Row>;
/** the city's table, by a path or a name that holds its id; nullptr: a city without one */
inline const Table* tableOf(const std::string& where) {
  static const bool off = std::getenv("FOOT_LOW_OFF") != nullptr; if (off || !ON) return nullptr;
  static const auto read = [](const char* const* l) { Table t; for (; *l; l++) { char* p; Row r; const long long id = std::strtoll(*l, &p, 10); r.flat = std::strtol(p, &p, 10) != 0; r.len = std::strtod(p, &p); r.h0 = std::strtod(p, &p); r.h1 = std::strtod(p, &p); for (double* v : {&r.x0, &r.z0, &r.x1, &r.z1}) *v = std::strtod(p, &p);
    const auto word = [&]() { while (*p == ' ') p++; std::string w; while (*p && *p != ' ') w += *p++; return w == "-" ? std::string() : w; }; r.kind = word(); r.width = std::strtod(p, &p); r.rail = word();
    while (*p) { const double s = std::strtod(p, &p); if (*p != ':') break; p++; r.s.push_back(s); r.y.push_back(std::strtod(p, &p)); } if (r.s.size() > 1) t.emplace(id, std::move(r)); } return t; };
  static const Table sf = read(SF), paris = read(PARIS);
  return where.find("san-francisco") != std::string::npos ? &sf : where.find("paris-centre") != std::string::npos ? &paris : nullptr;
}
/** the row's profile on the points from..to of a line (its way there runs backwards: rev); the points the profile needs are put in. Returns how many were put in, -1: not the way the table means.
 *  raw: the heights as baked, when h may already hold a lowered neighbour's; points put in are put in there too. */
inline int bend(const Row& r, std::vector<Point>& p, std::vector<double>& h, size_t from, size_t to, bool rev, std::vector<double>* raw = nullptr) {
  const std::vector<double>& was = raw ? *raw : h;
  double L = 0; for (size_t i = from + 1; i <= to; i++) L += std::hypot(p[i].x - p[i - 1].x, p[i].z - p[i - 1].z);
  if (L < 0.01 || std::fabs(L - r.len) > jsMax(SAME, r.len * 0.02) || std::fabs(was[from] - (rev ? r.h1 : r.h0)) > SAME || std::fabs(was[to] - (rev ? r.h0 : r.h1)) > SAME) return -1;
  const double k = r.len / L; const auto y = [&](double s) { return r.at(rev ? r.len - s * k : s * k); };
  std::vector<double> cut; for (size_t i = 1; i + 1 < r.s.size(); i++) cut.push_back((rev ? r.len - r.s[r.s.size() - 1 - i] : r.s[i]) / k);
  std::vector<Point> q; std::vector<double> g, w; double s = 0; size_t c = 0; int put = 0;
  for (size_t i = from; i <= to; i++) {
    if (i > from) { const Point a = p[i - 1], b = p[i]; const double l = std::hypot(b.x - a.x, b.z - a.z);
      for (; c < cut.size() && cut[c] < s + l - 0.05; c++) if (cut[c] > s + 0.05) { Point m = a; const double t = (cut[c] - s) / l; m.x = a.x + (b.x - a.x) * t; m.z = a.z + (b.z - a.z) * t; q.push_back(m); g.push_back(y(cut[c])); w.push_back(was[i - 1] + (was[i] - was[i - 1]) * t); put++; }
      s += l; }
    q.push_back(p[i]); g.push_back(y(s)); w.push_back(was[i]);
  }
  if (raw) { std::vector<double> nr(raw->begin(), raw->begin() + from); nr.insert(nr.end(), w.begin(), w.end()); nr.insert(nr.end(), raw->begin() + to + 1, raw->end()); raw->swap(nr); }
  std::vector<Point> np(p.begin(), p.begin() + from); np.insert(np.end(), q.begin(), q.end()); np.insert(np.end(), p.begin() + to + 1, p.end()); p.swap(np);
  std::vector<double> nh(h.begin(), h.begin() + from); nh.insert(nh.end(), g.begin(), g.end()); nh.insert(nh.end(), h.begin() + to + 1, h.end()); h.swap(nh);
  return put;
}
/** the ride graph cuts an edge short where junctions are drawn together: the way's piece that is left. gone1: its end is missing (else its start), L: metres left, h: the baked height at the cut */
inline Row rest(const Row& r, double L, bool gone1, double h) {
  Row q = r; if (L < r.len) { const double o = gone1 ? 0 : r.len - L; q.s.clear(); q.y.clear(); q.s.push_back(0); q.y.push_back(r.at(o)); for (size_t i = 0; i < r.s.size(); i++) if (r.s[i] > o + 0.05 && r.s[i] < o + L - 0.05) { q.s.push_back(r.s[i] - o); q.y.push_back(r.y[i]); } q.s.push_back(L); q.y.push_back(r.at(o + L)); }
  else for (double& s : q.s) s *= L / r.len;
  q.len = L; (gone1 ? q.h1 : q.h0) = h; return q;
}
/** a hand line of kind `gone`: a bridge the tiles cannot carry, with its stairs: not drawn, not walked, not ridden */
inline bool isGone(const Table* t, long long id) { if (!t) return false; const auto it = t->find(id); return it != t->end() && it->second.kind == "gone"; }
/** the ride edges over such ways, for closeStairs (stairs.hpp) */
inline std::vector<ride::StairStreet> goneRides(const Table* t, const ride::RideGraph& g) {
  std::vector<ride::StairStreet> r; if (t) for (const ride::RideEdge& e : g.edgeList) for (const ride::OverEntry& o : e.over) if (!e.points.empty() && isGone(t, (long long)o.id)) { const Point m = e.points[e.points.size() / 2]; r.push_back({e.id, m.x, m.z}); break; }
  return r;
}
/** a tile's ways, as it is read: returns how many were changed */
inline int lower(const Table* t, std::vector<PackedEdge>& edges) {
  if (!t) return 0; int n = 0; edges.erase(std::remove_if(edges.begin(), edges.end(), [&](const PackedEdge& e) { return e.foot && isGone(t, (long long)e.id); }), edges.end());
  for (PackedEdge& e : edges) { if (!e.foot || !e.heights) continue; const auto it = t->find((long long)e.id); if (it == t->end()) continue; const Row& r = it->second;
    std::vector<Point> p; for (size_t i = 0; i + 1 < e.points.size(); i += 2) p.push_back({e.points[i], e.points[i + 1]}); std::vector<double> h = *e.heights; if (p.size() < 2 || h.size() != p.size() || bend(r, p, h, 0, p.size() - 1, false) < 0) continue;
    n++; if (r.flat) { e.heights.reset(); e.ramp = false; continue; }   // a path on the ground again: no ramp, no bank
    Flat f; for (const Point& q : p) { f.push_back(q.x); f.push_back(q.z); } e.points = f; e.heights = h;
    if (r.width > 0) e.width = r.width; if (!r.kind.empty()) e.walkStyle = "sf-" + r.kind + (r.rail.empty() ? "" : ":" + r.rail); }
  return n;
}
/** the ride graph: a ride edge runs over one or more of the map's ways (RideEdge::over). Its columns, which the nearest-street grid reads, are written anew when points were put in */
inline int lower(const Table* t, ride::RideGraph& g) {
  if (!t) return 0; int n = 0; bool grown = false; std::set<const ride::RideEdge*> changed;
  for (ride::RideEdge& e : g.edgeList) { if (!e.hasHeights || e.heights.size() != e.points.size()) continue; std::vector<double> raw = e.heights;
    for (const ride::OverEntry& o : e.over) { const auto it = t->find((long long)o.id); if (it == t->end() || it->second.kind == "gone") continue;
      const Row& r = it->second; size_t a = 0, b = 0; double da = 0.5, db = 0.5; bool ha = false, hb = false; for (size_t i = 0; i < e.points.size(); i++) { const double u = std::hypot(e.points[i].x - r.x0, e.points[i].z - r.z0), v = std::hypot(e.points[i].x - r.x1, e.points[i].z - r.z1); if (u < da) { da = u; a = i; ha = true; } if (v < db) { db = v; b = i; hb = true; } }   // by place: `over` does not tell every piece of a ride edge
      if (!ha && !hb) { const size_t z = e.points.size() - 1; const double u = std::hypot(e.points[0].x - r.x0, e.points[0].z - r.z0), v = std::hypot(e.points[z].x - r.x0, e.points[z].z - r.z0); if (std::min(u, v) > CUT) {  continue; } a = u < v ? 0 : z; ha = true; } const Row* use = &r; Row cut;
      if (!ha || !hb) { size_t& m = ha ? b : a; const double x = ha ? r.x1 : r.x0, z = ha ? r.z1 : r.z0; size_t last = e.points.size() - 1; const auto far = [&](size_t i) { return std::hypot(e.points[i].x - x, e.points[i].z - z); }; const size_t f = ha ? a : b; m = f == 0 ? last : f == last ? 0 : far(0) < far(last) ? 0 : last;
        if (far(m) > 1) { double best = 1, bt = 0; size_t bi = 0; for (size_t i = 1; i <= last; i++) { const Point p = e.points[i - 1], q = e.points[i]; const double dx = q.x - p.x, dz = q.z - p.z, t = jsMax(0, jsMin(1, ((x - p.x) * dx + (z - p.z) * dz) / jsMax(1e-9, dx * dx + dz * dz))), d = std::hypot(p.x + dx * t - x, p.z + dz * t - z); if (d < best) { best = d; bt = t; bi = i; } }   // a joint of two ways that the ride edge has no point for: put in
          if (bi) { Point q = e.points[bi - 1]; q.x += (e.points[bi].x - q.x) * bt; q.z += (e.points[bi].z - q.z) * bt; const auto mid = [&](std::vector<double>& v) { v.insert(v.begin() + bi, v[bi - 1] + (v[bi] - v[bi - 1]) * bt); }; mid(e.heights); mid(raw); e.points.insert(e.points.begin() + bi, q); m = bi; size_t& other = ha ? a : b; if (other >= bi) other++; grown = true; } }
        if (a == b || std::hypot(e.points[m].x - x, e.points[m].z - z) > CUT) {  continue; } double L = 0; for (size_t i = std::min(a, b) + 1; i <= std::max(a, b); i++) L += std::hypot(e.points[i].x - e.points[i - 1].x, e.points[i].z - e.points[i - 1].z);
        if (L < 0.05 || L > r.len + (e.over.size() == 1 ? 2 : 1) * CUT) {  continue; } cut = rest(r, L, ha, raw[m]); use = &cut; }
      if (a == b) continue; if (std::fabs(raw[a] - use->h0) < LOOSE && std::fabs(raw[b] - use->h1) < LOOSE) { if (use != &cut) { cut = *use; use = &cut; } cut.h0 = raw[a]; cut.h1 = raw[b]; }
      const bool rev = b < a; const size_t lo = std::min(a, b), tail = e.points.size() - 1 - std::max(a, b); const int k = bend(*use, e.points, e.heights, std::min(a, b), std::max(a, b), rev, &raw);  if (k < 0) continue; changed.insert(&e);
      { const size_t hi = e.points.size() - 1 - tail; double l = 0; for (size_t i = 1; i <= lo; i++) l += std::hypot(e.points[i].x - e.points[i - 1].x, e.points[i].z - e.points[i - 1].z); const bool first = &o == &e.over.front(), last = &o == &e.over.back(); if (first && lo && l < CUT + 2) for (size_t i = 0; i < lo; i++) e.heights[i] = raw[i] + e.heights[lo] - raw[lo];   // the bit past the way's end, up to the drawn-together junction, goes with it
        l = 0; for (size_t i = hi + 1; i < e.points.size(); i++) l += std::hypot(e.points[i].x - e.points[i - 1].x, e.points[i].z - e.points[i - 1].z); if (last && tail && l < CUT + 2) for (size_t i = hi + 1; i < e.points.size(); i++) e.heights[i] = raw[i] + e.heights[hi] - raw[hi]; } n++; grown = grown || k > 0; } }
  // the junctions: every edge that ends at one stands at one height there, the lowest of the lowered ones; the others come down to it over their last BLEND metres
  std::unordered_map<ride::Id, double> node; for (const ride::RideEdge* c : changed) { const ride::RideEdge& e = *c; for (int k = 0; k < 2; k++) { const double y = k ? e.heights.back() : e.heights.front(); const auto r = node.emplace(k ? e.b : e.a, y); if (!r.second && y < r.first->second) r.first->second = y; } }
  if (!node.empty()) for (ride::RideEdge& e : g.edgeList) if (e.hasHeights && e.heights.size() == e.points.size() && e.points.size() > 1) for (int k = 0; k < 2; k++) { const auto it = node.find(k ? e.b : e.a); if (it == node.end()) continue; const size_t N = e.points.size(); const double d = it->second - (k ? e.heights.back() : e.heights.front()); if (std::fabs(d) < 0.02 || std::fabs(d) > 6) continue;
    double l = 0; for (size_t j = 0; j + 1 < N && l < BLEND; j++) { const size_t i = k ? N - 1 - j : j, m = k ? i - 1 : i + 1; e.heights[i] += d * (1 - l / BLEND); l += std::hypot(e.points[m].x - e.points[i].x, e.points[m].z - e.points[i].z); } }
  if (!grown) return n;
  ride::RideColumns& c = g.columns; std::vector<float> px, pz; std::vector<uint32_t> off{0}; px.reserve(c.px.size()); pz.reserve(c.pz.size());
  for (size_t i = 0; i < c.ids.size(); i++) { const auto it = g.edgeIdx.find((ride::Id)c.ids[i]); const ride::RideEdge* e = it == g.edgeIdx.end() ? nullptr : &g.edgeList[it->second];
    if (e && e->points.size() > c.pOff[i + 1] - c.pOff[i]) for (const Point& p : e->points) { px.push_back((float)p.x); pz.push_back((float)p.z); }
    else for (size_t p = c.pOff[i]; p < c.pOff[i + 1]; p++) { px.push_back(c.px[p]); pz.push_back(c.pz[p]); }
    off.push_back((uint32_t)px.size()); }
  c.px.swap(px); c.pz.swap(pz); c.pOff.swap(off); return n;
}
}  // namespace footlow
}  // namespace geo
