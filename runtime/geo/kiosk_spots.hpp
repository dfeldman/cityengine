// kiosk_spots.hpp — PORT-ONLY: where the news kiosks stand. settle(): a kiosk's place and heading: its back to the roadway, its open bay to the people on the pavement, clear of the road, walls, trees and the other furniture;
// it slides along its pavement to the nearest free place. The list of a city that OpenStreetMap knows too little of: places/kiosks.hpp.
#pragma once
#include <cmath>
#include <cstdlib>
#include <map>
#include <mutex>
#include <vector>
#include "carriageways.hpp"
#include "places/kiosks.hpp"
#include "tune.hpp"
namespace geo::kiosk_spots {
inline const bool SETTLE = std::getenv("GP_KIOSKOLD") == nullptr;   // (for the count before and after)
TUNE(double, SLIDE, 1.5); TUNE(double, SLIDE_FAR, 21); TUNE(double, SLIDE_FAR_ROUND, 48); TUNE(double, WALL_GAP_ROUND, .8); TUNE(double, KERB_GAP, .55); TUNE(double, WALL_GAP, 1.3); TUNE(double, CORNER_GAP, 4); TUNE(double, MAPPED, 45);
struct Size { double hw, back, front; }; struct Place { double x, z, yaw; bool ok; };
template <class C> std::pair<double, double> at(const C& c, double lat, double lon) { const double la = c.index["origin"]["lat"].n, lo = c.index["origin"]["lon"].n, KZ = M_PI / 180 * 6378137; return {(lon - lo) * KZ * std::cos(la * M_PI / 180), (lat - la) * KZ}; }
/** where the city has a list of its kiosks: does this mapped column hold a newsstand? */
template <class C> bool newsAt(const C& c, double x, double z) { double best = MAPPED; bool news = false; for (const auto& s : c.profile->template places<places::Kiosks>().spots) { const auto [a, b] = at(c, s.lat, s.lon); const double d = std::hypot(a - x, b - z); if (d < best) { best = d; news = s.news; } } return news; }
/** how far the things that do not step aside reach; 0: they do, or do not stand on the pavement */
inline double reach(const std::string& k, bool shelter, bool wide) { return k == "tramstop" ? 5 : k == "busstop" ? (shelter ? 2.5 : wide ? 3.2 : .5) : k == "metro" ? 3.4 : k == "sanisette" ? 2.2 : k == "column" ? .95 : k == "kiosk" ? 2.4 : k == "signals" || k == "billboard" ? .8 : k == "bikeshare" ? 2 : k == "statue" || k == "fountain" ? 1.5 : .45; }
/** the places already given, by city: no two kiosks settle on one spot */
struct Given { double x, z, px, pz; }; inline std::mutex GIVEN_MU; inline std::map<const void*, std::vector<Given>> GIVEN;
inline bool taken(const void* c, double x, double z, double px, double pz) { for (const Given& g : GIVEN[c]) if (std::hypot(g.x - x, g.z - z) > .05 && std::hypot(g.px - px, g.pz - pz) < 4.5) return true; return false; }
inline void give(const void* c, double x, double z, double px, double pz) { auto& v = GIVEN[c]; for (Given& g : v) if (std::hypot(g.x - x, g.z - z) <= .05) { g.px = px; g.pz = pz; return; } v.push_back({x, z, px, pz}); }
template <class C, class InBlock> Place settle(const C& c, const Carriageways& K, InBlock inBlock, double x, double z, const Size& S, bool awayFromCorners) {
  std::lock_guard<std::mutex> lock(GIVEN_MU); auto nrs = K.near(x, z); if (nrs.empty()) return {x, z, 0, false}; const CwNear* n0 = &nrs[0]; for (const auto& n : nrs) if (n.d - n.s->half < n0->d - n0->s->half) n0 = &n;
  const CwSeg& s = *n0->s; const double L = std::hypot(s.bx - s.ax, s.bz - s.az); if (L < .1) return {x, z, 0, false}; const double ux = (s.bx - s.ax) / L, uz = (s.bz - s.az) / L, t = (x - s.ax) * ux + (z - s.az) * uz; double side = (x - s.ax) * -uz + (z - s.az) * ux; const double far = awayFromCorners ? SLIDE_FAR_ROUND : SLIDE_FAR, wall = awayFromCorners ? WALL_GAP_ROUND : WALL_GAP; Place first{x, z, 0, false};
  for (int turn = 0; turn < (awayFromCorners ? 2 : 1); turn++) { const double sg = (side < 0 ? -1 : 1) * (turn ? -1 : 1), off = std::max(std::fabs(side), s.half + KERB_GAP + S.back);
  const double nx = -uz * sg, nz = ux * sg, yaw = std::atan2(nx, nz);   // away from the road
  const auto free = [&](double px, double pz) {
    if (awayFromCorners && K.whyNoFurniture(px, pz) != nullptr) return false;
    const auto pt = [&](double u, double v) { return std::pair<double, double>{px + uz * u + nx * v, pz - ux * u + nz * v}; };
    for (double u : {-S.hw, 0., S.hw}) { for (double v : {-S.back, S.front}) { const auto q = pt(u, v); if (K.inside(q.first, q.second, .15) || inBlock(q.first, q.second)) return false; } const auto q = pt(u, S.front + wall); if (inBlock(q.first, q.second)) return false; }
    const auto clear = [&](double qx, double qz, double r) { const double dx = qx - px, dz = qz - pz, u = std::fabs(dx * uz - dz * ux) - S.hw, v = dx * nx + dz * nz, w = v > 0 ? v - S.front : -v - S.back; return std::hypot(std::max(u, 0.), std::max(w, 0.)) > r; };
    const auto [tx, tz] = C::tileOf(px, pz);
    for (int a = -1; a <= 1; a++) for (int b = -1; b <= 1; b++) { const auto key = C::key(tx + a, tz + b);
      if (const auto* l = c.pointsIn.find(key)) for (const auto& f : *l) { if (std::hypot(f.x - x, f.z - z) < .05 || std::hypot(f.x - px, f.z - pz) > 12) continue; double fx = f.x, fz = f.z; if (f.kind == "busstop") { const auto r = K.toRoadside(fx, fz); fx = r.x; fz = r.z; } if (!clear(fx, fz, reach(f.kind, f.shelter, awayFromCorners))) return false; }
      if (const auto* l = c.plantingsIn.find(key)) for (size_t i = 0; i + 4 < l->size(); i += 5) if (std::fabs((*l)[i] - px) < 5 && std::fabs((*l)[i + 1] - pz) < 5 && !clear((*l)[i], (*l)[i + 1], .45)) return false;
      if (awayFromCorners) if (const auto* l = c.nodesIn.find(key)) for (double id : *l) if (const auto* j = c.nodes.find(id)) if (j->arms.size() > 2 && std::hypot(j->at.x - px, j->at.z - pz) < std::min(j->radius, 14.) + CORNER_GAP) return false; }
    return true; };
  const double bx = s.ax + ux * t + nx * off, bz = s.az + uz * t + nz * off;
  for (double d = 0; d <= far; d += SLIDE) for (double e : {1., -1.}) { if (d == 0 && e < 0) continue; const double px = bx + ux * d * e, pz = bz + uz * d * e; if (!taken(&c, x, z, px, pz) && free(px, pz)) { give(&c, x, z, px, pz); return {px, pz, yaw, true}; } }
  if (!turn) first = {bx, bz, yaw, false}; }
  return first;
}
}  // namespace geo::kiosk_spots
