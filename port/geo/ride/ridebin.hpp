// Port of src/city/ridebin.ts decodeRide + RideColumns + rideGrid/edgeOfPoint/rideOverIds/rideEdgeOver.
// Input: ride-<mode>.bin bytes + ride-<mode>.side.json text. Edges are materialized eagerly (the TS keeps an LRU of 4096 and views
// the columns; TODO(native): a column view for mobile memory — the Navigator only needs points/heights/over of the edges near the rider).
#pragma once
#include "../profile/profile.hpp"
#include "datafs.hpp"
#include <cstring>
#include <fstream>
#include <map>
#include <set>
#include <sstream>
#include "json.hpp"
#include "graph.hpp"
#include "../traffic/turned_map.hpp"
#include "stairs.hpp"
#include "foot_low.hpp"

namespace geo {
namespace ride {

namespace detail {
struct Col {
  std::string kind;
  size_t len = 0;
  std::vector<double> v;  // widened to double, as JS reads typed arrays
};
inline double readKind(const unsigned char* base, const std::string& kind, size_t k) {
  if (kind == "f32") { float f; std::memcpy(&f, base + k * 4, 4); return f; }
  if (kind == "f64") { double d; std::memcpy(&d, base + k * 8, 8); return d; }
  if (kind == "i32") { int32_t d; std::memcpy(&d, base + k * 4, 4); return d; }
  if (kind == "u32") { uint32_t d; std::memcpy(&d, base + k * 4, 4); return d; }
  if (kind == "u16") { uint16_t d; std::memcpy(&d, base + k * 2, 2); return d; }
  return base[k];  // u8
}
inline size_t kindBytes(const std::string& k) { return k == "f64" ? 8 : (k == "f32" || k == "i32" || k == "u32") ? 4 : k == "u16" ? 2 : 1; }

// Object.assign(e, x) for the sidecar's rare fields, and the dictionary / scalar columns
inline void setField(RideEdge& e, const std::string& k, const Json& v) {
  auto num = [&](double& d) { if (v.type == Json::Num) d = v.n; };
  if (k == "id") e.id = (Id)v.n; else if (k == "a") e.a = (Id)v.n; else if (k == "b") e.b = (Id)v.n;
  else if (k == "width") num(e.width); else if (k == "walk") num(e.walk);
  else if (k == "surface") e.surface = v.s; else if (k == "name") e.name = v.s; else if (k == "kind") e.kind = v.s; else if (k == "service") e.service = v.s;
  else if (k == "lane") e.lane = v.n; else if (k == "layer") e.layer = v.n;
  else if (k == "ease") { e.ease.clear(); for (const Json& x : v.a) e.ease.push_back(x.n); }
  else if (v.type == Json::Bool) {
    bool* f = k == "foot" ? &e.foot : k == "oneway" ? &e.oneway : k == "onewayBack" ? &e.onewayBack : k == "tunnel" ? &e.tunnel : k == "bore" ? &e.bore
      : k == "raised" ? &e.raised : k == "bridge" ? &e.bridge : k == "trail" ? &e.trail : k == "crossing" ? &e.crossing : k == "passage" ? &e.passage
      : k == "noBike" ? &e.noBike : k == "authored" ? &e.authored : k == "ridden" ? &e.ridden : nullptr;
    if (f) *f = v.b;
  }
}
}  // namespace detail

// ridebin.ts:191 decodeRide
inline RideGraph decodeRide(const std::string& bin, const std::string& sideJson) {
  const Json side = Json::parse(sideJson);
  const size_t E = (size_t)side["edges"].n;
  std::map<std::string, detail::Col> c;
  for (const Json& col : side["cols"].a) {
    detail::Col k;
    k.kind = col["kind"].s;
    k.len = (size_t)col["len"].n;
    const size_t off = (size_t)col["off"].n;
    const unsigned char* base = (const unsigned char*)bin.data() + off;
    k.v.resize(k.len);
    for (size_t i = 0; i < k.len; i++) k.v[i] = detail::readKind(base, k.kind, i);
    c[col["name"].s] = std::move(k);
  }
  const auto& px = c["px"].v; const auto& pz = c["pz"].v; const auto& ph = c["ph"].v; const auto& pOff = c["pOff"].v;
  RideGraph g;
  const double INT_ABSENT = -2147483648.0;
  RideColumns& rc = g.columns;
  for (double v : px) rc.px.push_back((float)v);
  for (double v : pz) rc.pz.push_back((float)v);
  for (double v : pOff) rc.pOff.push_back((uint32_t)v);
  for (double v : c["oOff"].v) rc.oOff.push_back((uint32_t)v);
  rc.oId = c["oId"].v;
  rc.ids.assign(E, 0);
  std::vector<std::string> numNames, flagNames;
  for (const Json& k : side["nums"].a) numNames.push_back(k.s);
  for (const Json& k : side["flags"].a) flagNames.push_back(k.s);
  const Json& dicts = side["dicts"];
  const Json& extra = side["extra"];
  std::unordered_map<size_t, const Json*> extraAt;
  for (auto& kv : extra.o) extraAt[(size_t)std::stoull(kv.first)] = &kv.second;
  auto addNode = [&](Id id, size_t p, Id eid) {
    auto it = g.nodeIdx.find(id);
    if (it == g.nodeIdx.end()) {
      g.nodeIdx[id] = g.nodeList.size();
      g.nodeList.push_back({id, {px[p], pz[p]}, {}});
      it = g.nodeIdx.find(id);
    }
    Node& n = g.nodeList[it->second];
    if (std::find(n.edges.begin(), n.edges.end(), eid) == n.edges.end()) n.edges.push_back(eid);
  };
  for (size_t i = 0; i < E; i++) {
    RideEdge e;
    for (const std::string& k : numNames) {
      const detail::Col& col = c["n:" + k];
      const double v = col.v[i];
      if (std::isnan(v) || v == INT_ABSENT) continue;
      if (k == "id") e.id = (Id)v; else if (k == "a") e.a = (Id)v; else if (k == "b") e.b = (Id)v; else if (k == "width") e.width = v; else if (k == "walk") e.walk = v;
      else if (k == "layer") e.layer = v; else if (k == "lane") e.lane = v;
    }
    for (auto& kv : dicts.o) {
      const double v = c["d:" + kv.first].v[i];
      if (v != 0) { Json s = kv.second[(size_t)v - 1]; detail::setField(e, kv.first, s); }
    }
    const uint32_t fl = (uint32_t)c["flags"].v[i], nf = (uint32_t)c["noflags"].v[i];
    for (size_t b = 0; b < flagNames.size(); b++) {
      if (fl & (1u << b)) detail::setField(e, flagNames[b], Json(true));
      else if (nf & (1u << b)) detail::setField(e, flagNames[b], Json(false));
    }
    auto ex = extraAt.find(i);
    if (ex != extraAt.end()) for (auto& kv : ex->second->o) detail::setField(e, kv.first, kv.second);
    const size_t p0 = (size_t)pOff[i], p1 = (size_t)pOff[i + 1];
    for (size_t p = p0; p < p1; p++) e.points.push_back({px[p], pz[p]});
    if (c["hasH"].v[i] != 0) { e.hasHeights = true; for (size_t p = p0; p < p1; p++) e.heights.push_back(ph[p]); }
    const size_t o0 = (size_t)rc.oOff[i], o1 = (size_t)rc.oOff[i + 1];
    for (size_t o = o0; o < o1; o++) e.over.push_back({c["oId"].v[o], c["oRev"].v[o] == 1, c["oLen"].v[o]});
    // length is not in the file (packRide drops it): sum the segments here, from the columns
    double L = 0;
    for (size_t p = p0 + 1; p < p1; p++) L += jsHypot({px[p] - px[p - 1], pz[p] - pz[p - 1]});
    e.length = L;
    rc.ids[i] = (double)e.id;
    if (g.edgeIdx.count(e.id)) continue;
    g.edgeIdx[e.id] = g.edgeList.size();
    g.edgeList.push_back(std::move(e));
    const RideEdge& re = g.edgeList.back();
    addNode(re.a, p0, re.id);
    addNode(re.b, p1 - 1, re.id);
  }
  return g;
}

inline std::string readBytes(const std::string& path) {
  std::string s;
  geo::datafs::read(path, s);  // (pack or loose file; "" when missing, as before)
  return s;
}
inline RideGraph loadRide(const std::string& dir, const std::string& mode = "bike") {
  RideGraph g = decodeRide(readBytes(dir + "/ride-" + mode + ".bin"), readBytes(dir + "/ride-" + mode + ".side.json"));
  const ProfilePtr profile = profile::loadFor(dir);
  footlow::lower(footlow::tableOf(*profile), g);   // (port) the same footbridges as in the tiles (foot_low.hpp)
  if (mode == "bike") {
    const auto own = stairStreets(profile->places<places::Stairs>(), Projection(profile->origin));
    closeStairs(g, own, footlow::goneRides(footlow::tableOf(*profile), g));
  }
  turned_map::turnRides(g);   // (tests only)
  markSlips(g);
  // (port) the whole city's streets stay for the ride: without the room their lists grew into
  for (RideEdge& e : g.edgeList) { e.points.shrink_to_fit(); e.heights.shrink_to_fit(); e.over.shrink_to_fit(); }
  for (Node& n : g.nodeList) n.edges.shrink_to_fit();
  RideColumns& c = g.columns; c.px.shrink_to_fit(); c.pz.shrink_to_fit(); c.pOff.shrink_to_fit(); c.oOff.shrink_to_fit();
  return g;
}

// ridebin.ts:278 the index (into the columns) of the first ride edge running over map edge `id`, or -1
inline long rideEdgeOver(const RideGraph& g, double id) {
  const RideColumns& c = g.columns;
  for (size_t k = 0; k < c.oId.size(); k++) if (c.oId[k] == id) {
    long lo = 0, hi = (long)c.oOff.size() - 2;
    while (lo < hi) { const long mid = (lo + hi + 1) >> 1; if (c.oOff[mid] <= k) lo = mid; else hi = mid - 1; }
    return lo;
  }
  return -1;
}
// ridebin.ts:270
inline std::set<double> rideOverIds(const RideGraph& g) { return std::set<double>(g.columns.oId.begin(), g.columns.oId.end()); }

// ridebin.ts:290 the grid over the columns' segments, for nearest-point questions: cell (m)
constexpr double RIDE_GRID = 100;
struct RideGrid { double x0 = 0, z0 = 0; long nx = 0, nz = 0; std::vector<uint32_t> start, seg; };
// ridebin.ts:318 which edge (column index) holds point p
inline size_t edgeOfPoint(const RideColumns& c, size_t p) {
  size_t lo = 0, hi = c.pOff.size() - 2;
  while (lo < hi) { const size_t mid = (lo + hi + 1) >> 1; if (c.pOff[mid] <= p) lo = mid; else hi = mid - 1; }
  return lo;
}
// ridebin.ts:294 every segment (by its second point's index) filed in the cells its box touches
inline RideGrid rideGrid(const RideColumns& c) {
  double x0 = INFINITY, z0 = INFINITY, x1 = -INFINITY, z1 = -INFINITY;
  for (size_t i = 0; i < c.px.size(); i++) { x0 = jsMin(x0, c.px[i]); x1 = jsMax(x1, c.px[i]); z0 = jsMin(z0, c.pz[i]); z1 = jsMax(z1, c.pz[i]); }
  if (!(x1 >= x0)) { x0 = z0 = 0; x1 = z1 = 1; }
  const double C = RIDE_GRID;
  const long nx = (long)std::floor((x1 - x0) / C) + 1, nz = (long)std::floor((z1 - z0) / C) + 1;
  auto each = [&](const std::function<void(long, size_t)>& f) {
    for (size_t ei = 0; ei < c.ids.size(); ei++) for (size_t p = c.pOff[ei] + 1; p < c.pOff[ei + 1]; p++) {
      const long ax = (long)std::floor((jsMin(c.px[p - 1], c.px[p]) - x0) / C), bx = (long)std::floor((jsMax(c.px[p - 1], c.px[p]) - x0) / C);
      const long az = (long)std::floor((jsMin(c.pz[p - 1], c.pz[p]) - z0) / C), bz = (long)std::floor((jsMax(c.pz[p - 1], c.pz[p]) - z0) / C);
      for (long gx = ax; gx <= bx; gx++) for (long gz = az; gz <= bz; gz++) f(gz * nx + gx, p);
    }
  };
  std::vector<uint32_t> count(nx * nz + 1, 0);
  each([&](long cell, size_t) { count[cell + 1]++; });
  for (size_t i = 1; i < count.size(); i++) count[i] += count[i - 1];
  std::vector<uint32_t> seg(count[nx * nz]), fill(count.begin(), count.begin() + nx * nz);
  each([&](long cell, size_t p) { seg[fill[cell]++] = (uint32_t)p; });
  return {x0, z0, nx, nz, count, seg};
}

}  // namespace ride
}  // namespace geo
