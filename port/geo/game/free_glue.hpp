#pragma once
// free_glue.hpp — the free rider (ride/free_rider.hpp) in the game's loop: the vehicles it runs into, its falls, its frame in place of the rail's
#include "../ride/free_rider.hpp"
#include "loop.hpp"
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
}  // namespace game
}  // namespace geo
