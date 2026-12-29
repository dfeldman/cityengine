#pragma once
// free_glue.hpp — the free rider (ride/free_rider.hpp) in the game's loop: the vehicles it runs into, its falls, its frame in place of the rail's
#include "../places/tours.hpp"
#include "../city_data.hpp"
#include "../ride/free_rider.hpp"
#include "loop.hpp"
#include "../places/bridge_walks.hpp"
namespace geo {
namespace game {
inline bool TUNE_HANDS_OFF_SPARED = true;   // false: as before (the soak test compares)
inline void attachFree(GameLoop& loop, ride::FreeRider& r) {
  GameLoop* l = &loop; r.heightAt = loop.world.heightAt; loop.freeStep = [&r](const ride::FrameIn& f) { return r.step(f); };
  r.bodies = [l, &r](double x, double z, double R, std::vector<ride::MovingBox>& out) {   // as Traffic::solidAt: what is let through is not there, nor what stands on another level; a fast one is the collision's own (loop.hpp)
    std::vector<sim::MovingBox> q; l->traffic.movingBoxes({x, z}, R, q);
    for (const auto& m : q) if (!m.bottom || std::fabs(*m.bottom - r.y) <= 3.5) { ride::MovingBox b; b.box = {m.x, m.z, m.heading, m.halfLen, m.halfWid}; b.vx = m.vx; b.vz = m.vz; out.push_back(b); }
  };
  r.people = [l, &r](double x, double z, double R, std::vector<ride::Passer>& out) { for (auto& p : l->crowd.all()) { const sim::Walker& w = *p; if (std::fabs(w.at.x - x) > R || std::fabs(w.at.z - z) > R || (w.y && std::fabs(*w.y - r.y) > 3.5)) continue; if (w.kind == sim::WalkerKind::Cycle && l->cyclistPassed(w.id)) continue; const double s = std::sin(w.heading) * w.speed, c = std::cos(w.heading) * w.speed; out.push_back({w.at.x, w.at.z, s, c}); if (w.dog) out.push_back({w.dogAt.x, w.dogAt.z, s, c}); } };
  l->handsOff = [&r] { return TUNE_HANDS_OFF_SPARED && !r.person(); };
  r.onHit = [l](const ride::FreeHit& h) { if (!h.vehicle && !l->tumbling()) { l->tumble(h.side); if (l->collided) l->collided(); } };
}
/** a long bridge's walks (places/bridge_walks.hpp): on the Golden Gate their middles lie 11.7 m each side of the model's own axis (landmarks/sf_golden_gate.hpp: guard 9.85, rail 13.5; place and bearing: public/landmarks/san-francisco/bridges.json) */
inline void attachDeck(sim::Crowd& crowd, const CityData& cd) {
  const auto& walks = cd.profile->places<places::BridgeWalks>().walks; if (!cd.proj || walks.empty()) return;
  const auto& b = walks[0]; const Point c = cd.proj->toLocal(b.at); const double a = b.heading * 3.14159265358979 / 180, ux = std::sin(a), uz = std::cos(a), middle = b.middle, half = b.half; constexpr double NEAR = 3;
  crowd.deckMiddle = [=](Point p) { const double o = (p.x - c.x) * uz - (p.z - c.z) * ux, k = std::copysign(middle, o) - o; return std::fabs(k) > NEAR || std::fabs(p.z - c.z) > half ? p : Point{p.x + k * uz, p.z - k * ux}; };
}
/** free riding with no goal: the bike leads itself (ride/wander.hpp). Water: the sea and the Seine by the ground's height; sights: the tours' and the ones ridden past */
inline void attachWander(ride::FreeRider& r, CityData& cd) {
  auto w = std::make_shared<ride::Wander>(r.rides); CityData* c = &cd; const double level = cd.profile->water.wetBelow;
  w->wet = [c, level](double x, double z) { return c->terrain && c->terrain->rawHeightAt(x, z) < level; };
  if (cd.proj) { const auto& t = cd.profile->places<places::Tours>(); auto add = [&](double lat, double lon) { const Point p = cd.proj->toLocal({lat, lon}); w->sights.push_back(p); }; for (auto& q : t.sights) add(q.lat, q.lon); for (auto& u : t.tours) for (auto& q : u.stops) if (!q.text.empty()) add(q.lat, q.lon); }
  r.frame.wander = std::move(w);
}
}  // namespace game
}  // namespace geo
