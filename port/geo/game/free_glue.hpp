#pragma once
// free_glue.hpp — the free rider (ride/free_rider.hpp) in the game's loop: the vehicles it runs into, its falls, its frame in place of the rail's
#include "../ride/free_rider.hpp"
#include "loop.hpp"
namespace geo {
namespace game {
inline void attachFree(GameLoop& loop, ride::FreeRider& r) {
  GameLoop* l = &loop; r.heightAt = loop.world.heightAt; loop.freeStep = [&r](const ride::FrameIn& f) { return r.step(f); };
  r.bodies = [l, &r](double x, double z, double R, std::vector<ride::MovingBox>& out) {   // as Traffic::solidAt: what is let through is not there, nor what stands on another level; a fast one is the collision's own (loop.hpp)
    auto take = [&](const sim::Vehicle& v) { if (v.bumped || v.passed || std::fabs(v.at.x - x) > R + 6 || std::fabs(v.at.z - z) > R + 6 || (v.y && std::fabs(*v.y - r.y) > 3.5)) return; ride::MovingBox b; const sim::Size s = v.size ? *v.size : v.kind == sim::VehicleKind::Bus ? sim::SIZE_bus : sim::SIZE_car; b.box = sim::boxOf(v.at.x, v.at.z, v.heading, s); b.vx = std::sin(v.heading) * v.speed; b.vz = std::cos(v.heading) * v.speed; out.push_back(b); };
    for (auto& v : l->traffic.all()) take(*v); for (auto* v : l->traffic.tramList()) take(*v); for (auto* v : l->traffic.parkedList()) take(*v);
  };
  r.people = [l, &r](double x, double z, double R, std::vector<ride::Passer>& out) { for (auto& p : l->crowd.all()) { const sim::Walker& w = *p; if (std::fabs(w.at.x - x) > R || std::fabs(w.at.z - z) > R || (w.y && std::fabs(*w.y - r.y) > 3.5)) continue; if (w.kind == sim::WalkerKind::Cycle && l->cyclistPassed(w.id)) continue; const double s = std::sin(w.heading) * w.speed, c = std::cos(w.heading) * w.speed; out.push_back({w.at.x, w.at.z, s, c}); if (w.dog) out.push_back({w.dogAt.x, w.dogAt.z, s, c}); } };
  r.onHit = [l](const ride::FreeHit& h) { if (!h.vehicle && !l->tumbling()) { l->tumble(h.side); if (l->collided) l->collided(); } };
}
}  // namespace game
}  // namespace geo
