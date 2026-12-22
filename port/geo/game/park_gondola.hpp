// park_gondola.hpp — Salesforce Park's gondola (game.ts:1696-1716): not in OSM's railways, so its track is laid where the Transit Center model is placed
#pragma once
#include "../js_trig.hpp"
#include "../projection.hpp"
#include "../sim/trains.hpp"
namespace geo {
namespace game {
// public/landmarks/san-francisco/transbay.json "Salesforce Transit Center": where it is placed
constexpr double TC_LAT = 37.7891166, TC_LON = -122.3968718, TC_ROTATE = 135, TC_BASE_Y = -81.5;
inline sim::TrainRailIn parkGondola(const Projection& pr) {
  const double GX = -102, skinW = 28 * (1 + 0.058 * jsSin(GX / 33) + 0.03 * jsSin(GX / 12.5 + 1.1));   // city/sf/bridges.ts:298 loopSide
  const double ax = -101.1, az = -67.5, ay = 0.94, bx = GX, bz = -(skinW - 6.2), by = 21 + 0.05;       // :352 GONDOLA_TRACK
  const auto c = pr.toLocal({TC_LAT, TC_LON}); const double r = TC_ROTATE * 3.14159265358979323846 / 180, co = jsCos(r), si = jsSin(r);
  sim::TrainRailIn t; t.id = -573719373; t.kind = "tram"; t.gondola = true; t.heights.emplace();
  for (int i = 0; i < 6; i++) { const double f = i / 5.0, x = ax + f * (bx - ax), z = az + f * (bz - az); t.points.push_back(c.x + x * co + z * si); t.points.push_back(c.z - x * si + z * co); t.heights->push_back(TC_BASE_Y + ay + f * (by - ay)); }
  return t;
}
}  // namespace game
}  // namespace geo
