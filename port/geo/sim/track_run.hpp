// track_run.hpp — game.ts:1720 life.trackDirection: which way a street track runs, from where it lies in its street. PORT-ONLY: only streets that run along with the track are asked (a cross street at its middle gave a wrong way).
#pragma once
#include "trains.hpp"
#include "traffic.hpp"
namespace geo { namespace sim {
inline std::optional<TrackDir> trackRun(const std::vector<ProfPt>& pts, const std::function<std::vector<const ride::RideEdge*>(double, double)>& edgesNear, double sign = 1) {   // sign: traffic/side.hpp
  double n = 0, acc = 0; for (size_t i = 1; i < pts.size(); i++) n += jsHypot({pts[i].x - pts[i - 1].x, pts[i].z - pts[i - 1].z});
  Point mid{pts[0].x, pts[0].z}, dir{0, 1};
  for (size_t i = 1; i < pts.size(); i++) { const double l = jsHypot({pts[i].x - pts[i - 1].x, pts[i].z - pts[i - 1].z}); if (acc + l >= n / 2) { const double t = (n / 2 - acc) / jsOr1(l); dir = {(pts[i].x - pts[i - 1].x) / jsOr1(l), (pts[i].z - pts[i - 1].z) / jsOr1(l)}; mid = {pts[i - 1].x + (pts[i].x - pts[i - 1].x) * t, pts[i - 1].z + (pts[i].z - pts[i - 1].z) * t}; break; } acc += l; }
  const ride::RideEdge* best = nullptr; double bd = 12; Point q{};
  for (const ride::RideEdge* e : edgesNear(mid.x, mid.z)) { if (!e || e->foot) continue; for (size_t i = 1; i < e->points.size(); i++) {
    const Point a = e->points[i - 1], b = e->points[i]; const double ex = b.x - a.x, ez = b.z - a.z, dd = ex * ex + ez * ez; if (dd < 1e-9 || std::fabs(ex * dir.x + ez * dir.z) < 0.8 * std::sqrt(dd)) continue;
    const double t = jsMax(0, jsMin(1, ((mid.x - a.x) * ex + (mid.z - a.z) * ez) / dd)); const Point p{a.x + ex * t, a.z + ez * t}; const double d = jsHypot({mid.x - p.x, mid.z - p.z}); if (d < bd) { bd = d; q = p; best = e; } } }
  if (!best) return std::nullopt; if (bd < 0.5) return TrackDir{std::nullopt, bd, laneOf(*best), false};
  if (best->oneway) { double sx = best->points.back().x - best->points[0].x, sz = best->points.back().z - best->points[0].z; if (best->onewayBack) { sx = -sx; sz = -sz; } return TrackDir{sx * dir.x + sz * dir.z >= 0 ? 1 : -1, bd, bd, true}; }
  return TrackDir{sign * ((mid.x - q.x) * dir.z - (mid.z - q.z) * dir.x) > 0 ? 1 : -1, bd, laneOf(*best), false};
}
} }
