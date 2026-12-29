#pragma once
// street_rules.h — who may drive where and how thick traffic and people are (game.ts:1310-1435): the city's zones (ZoneProps.traffic / .crowd), and San Francisco's own rules:
// Market Street without private cars, Sunset Dunes and passages with none, slow streets and service lanes with a few.
#include "tune.hpp"
#include <algorithm>
#include <map>
#include <memory>
#include <string>
#include <vector>
#include "../../geo/city_data.hpp"
#include "../../geo/projection.hpp"
#include "../../geo/ride/graph.hpp"
#include "../../geo/sim/traffic.hpp"
#include "../../geo/town.hpp"

namespace gp::rules {
using Edge = geo::ride::RideEdge;
TUNE(double, SLOW_SHARE, 0.15); TUNE(double, SERVICE_SHARE, 0.25); TUNE(double, SLOW_OFF_M, 60);   // 10th Street, where Market Street's private cars end, in the city's metres
inline geo::Point middle(const Edge& e) { return e.points[e.points.size() / 2]; }
/** game.ts:1308 zoneProp: the factor of the first zone, highest priority first, that holds a point */
inline std::function<double(geo::Point)> zoneProp(const geo::Json& index, const char* key) {
  struct Zone { double pr, k, x0 = 1e18, z0 = 1e18, x1 = -1e18, z1 = -1e18; std::vector<double> r; }; auto zs = std::make_shared<std::vector<Zone>>();
  if (const geo::Json* a = index.find("zones"); a && a->type == geo::Json::Arr) for (const geo::Json& z : a->a) {
    const geo::Json *ps = z.find("props"), *v = ps ? ps->find(key) : nullptr, *r = z.find("ring"), *p = z.find("priority"); if (!v || v->type != geo::Json::Num || !r) continue;
    Zone q; q.pr = p ? p->n : 0; q.k = v->n; for (size_t i = 0; i + 1 < r->a.size(); i += 2) { const double x = r->a[i].n / 100, y = r->a[i + 1].n / 100; q.r.push_back(x); q.r.push_back(y); q.x0 = std::min(q.x0, x); q.x1 = std::max(q.x1, x); q.z0 = std::min(q.z0, y); q.z1 = std::max(q.z1, y); }
    if (q.r.size() >= 6) zs->push_back(std::move(q));
  }
  std::stable_sort(zs->begin(), zs->end(), [](const Zone& a, const Zone& b) { return a.pr > b.pr; });
  return [zs](geo::Point p) {
    for (const Zone& q : *zs) {
      if (p.x < q.x0 || p.x > q.x1 || p.z < q.z0 || p.z > q.z1) continue; bool in = false; const auto& r = q.r;
      for (size_t i = 0, j = r.size() - 2; i < r.size(); j = i, i += 2) if ((r[i + 1] > p.z) != (r[j + 1] > p.z) && p.x < ((r[j] - r[i]) * (p.z - r[i + 1])) / (r[j + 1] - r[i + 1]) + r[i]) in = !in;
      if (in) return q.k;
    }
    return 1.0;
  };
}
inline void fill(geo::sim::TrafficOptions& o, const geo::CityData& cd) {
  const geo::profile::StreetRules& all = cd.profile->streetRules; const auto have = [&](const char* rule) { for (const auto& q : all) if (q.rule == rule) return true; return false; }; o.zoneFactor = zoneProp(cd.index, "traffic");
  if (cd.profile->traits.downtownGrid && geo::town::on()) { auto z = o.zoneFactor; o.zoneFactor = [z](geo::Point p) { return z(p) * geo::town::cars(p.x, p.z); }; o.taxis = [](geo::Point p) { return geo::town::taxis(p.x, p.z); };
    o.bayLeft = [](const Edge& e) { return e.oneway && !e.bridge && !e.tunnel && !e.park && (geo::town::bays(e.width, std::isnan(e.walk) ? 0 : e.walk, true, e.kind, e.name) & 2) ? (double)geo::town::BAY_DEEP : 0.0; }; }
  if (have("noCars")) o.carFree = [p = cd.profile](const Edge& e) { for (const auto& q : p->streetRules) if (q.rule == "noCars" && e.name == q.name && !e.points.empty() && middle(e).x > q.eastOf) return true; return false; };
  struct Shut { std::string name; double z0, z1; }; std::vector<Shut> shut;   // a stretch from south to north
  if (cd.proj) for (const auto& q : all) if (q.rule == "closed" && q.from.size() == 2 && q.to.size() == 2) { const double a = cd.proj->toLocal({q.from[0], q.from[1]}).z, b = cd.proj->toLocal({q.to[0], q.to[1]}).z; shut.push_back({q.name, std::min(a, b), std::max(a, b)}); }
  o.closed = [shut](const Edge& e) {
    if (e.kind == "service" && (e.passage || e.service == "driveway" || e.service == "parking_aisle" || e.service == "drive-through")) return true;
    for (const Shut& q : shut) if (e.name == q.name && !e.points.empty()) { const double z = middle(e).z; if (z > q.z0 && z < q.z1) return true; }
    return false;
  };
  struct Slow { std::string name; bool whole = true; geo::Point a{}, b{}; }; auto slow = std::make_shared<std::vector<Slow>>();
  if (cd.proj) for (const auto& r : all) if (r.rule == "slow") {
    Slow q; q.name = r.name; if (r.from.size() == 2 && r.to.size() == 2) { q.whole = false; q.a = cd.proj->toLocal({r.from[0], r.from[1]}); q.b = cd.proj->toLocal({r.to[0], r.to[1]}); }
    slow->push_back(std::move(q));
  }
  auto memo = std::make_shared<std::map<geo::ride::Id, double>>();
  o.edgeFactor = [slow, memo](const Edge& e) {
    const auto it = memo->find(e.id); if (it != memo->end()) return it->second; double f = e.kind == "service" ? SERVICE_SHARE : 1; if (e.points.empty()) return f; const geo::Point m = middle(e);
    for (const Slow& s : *slow) if (s.name == e.name) {
      if (s.whole) { f = SLOW_SHARE; break; } const double dx = s.b.x - s.a.x, dz = s.b.z - s.a.z, l = dx * dx + dz * dz, L2 = l > 0 ? l : 1, t = ((m.x - s.a.x) * dx + (m.z - s.a.z) * dz) / L2, off = std::fabs((m.x - s.a.x) * dz - (m.z - s.a.z) * dx) / std::sqrt(L2);
      if (t > -0.01 && t < 1.01 && off < SLOW_OFF_M) { f = SLOW_SHARE; break; }
    }
    (*memo)[e.id] = f; return f;
  };
}
}  // namespace gp::rules
