// quay_safe — the free rider and the walkers on three lower quays of the Seine: steered at the water again and again, then hands off. Nobody in the river, nobody in a kerb, nobody stuck, no unseen wall away from the edge.
//   bin/quay_safe     built and run on builder.internal: T=quay_safe build/live/quaiwall2/ends.sh TAG x
#define main free_rider_main
#include "free_rider_test.cpp"
#undef main
#include "quays.hpp"
int main() {
  struct Spot { const char* name; double la, lo; }; int bad = 0;
  for (const Spot& q : {Spot{"Megisserie, below Pont Neuf", 48.858377, 2.341831}, Spot{"Port des Champs-Elysees", 48.863252, 2.316682}, Spot{"Port d'Austerlitz side", 48.836166, 2.378172}, Spot{"street: Tournelle", 48.849763, 2.355916}, Spot{"street: Grands Augustins", 48.854504, 2.342930}, Spot{"street: Orsay", 48.861245, 2.324020}, Spot{"Arsenal, wall drawn again", 48.848327, 2.366509}, Spot{"Tournelle below, wall drawn again", 48.850645, 2.356987}}) {
    Town c("paris-centre", 2); City city(c.cd.index, c.cd.regions, c.root + "/public/cities/paris-centre/v3/"); auto water = quays::prepareWater(city.water, *city.terrain, city.region["riverDrop"].num(0));
    const auto wet = [&](double x, double z) { for (auto& w : water) if (x >= w.x0 && x <= w.x1 && z >= w.z0 && z <= w.z1 && w.wet(x, z)) return c.cd.heightAt(x, z) < w.level + .35; return false; };   // (the outline reaches under many a dry quay)
    const auto edgeAt = [&](double x, double z) { double d = 99; for (const QuayWall& w : city.quayWalls) { const double L2 = (w.bx - w.ax) * (w.bx - w.ax) + (w.bz - w.az) * (w.bz - w.az); if (L2 < .04) continue; const double t = std::clamp(((x - w.ax) * (w.bx - w.ax) + (z - w.az) * (w.bz - w.az)) / L2, 0., 1.); d = std::min(d, std::hypot(x - w.ax - t * (w.bx - w.ax), z - w.az - t * (w.bz - w.az))); } return d; };
    const Point p = c.cd.proj->toLocal({q.la, q.lo}); const ride::RideEdge* best = nullptr; double bd = 1e9, bs = 0;
    for (const auto& e : c.rides.edgeList) { double s = 0; for (size_t i = 1; i < e.points.size(); i++) { const auto &a = e.points[i - 1], &b = e.points[i]; const double L = std::hypot(b.x - a.x, b.z - a.z), t = L > 0 ? std::clamp(((p.x - a.x) * (b.x - a.x) + (p.z - a.z) * (b.z - a.z)) / (L * L), 0., 1.) : 0, d = std::hypot(p.x - a.x - t * (b.x - a.x), p.z - a.z - t * (b.z - a.z)); if (d < bd) { bd = d; best = &e; bs = s + L * t; } s += L; } }
    double inWater = 0, far = 0, stuck = 0, longest = 0, edgeLeast = 99, walkerS = 0; long walkWet = 0, walkEdge = 0, stops = 0; const auto look = [&](double dt) { if (wet(c.rider->x, c.rider->z) && c.rider->y < c.cd.heightAt(c.rider->x, c.rider->z) + 1.5) inWater += dt; };
    const auto walkers = [&] { for (auto& w : c.crowd->all()) { if (std::hypot(w->at.x - c.rider->x, w->at.z - c.rider->z) > 150) continue; walkerS++; if (w->level) continue; if (wet(w->at.x, w->at.z)) walkWet++; else if (edgeAt(w->at.x, w->at.z) < .45) walkEdge++; } };
    for (int k = 0; k < 16; k++) { c.nav->placeAt({best->id, std::clamp(bs, 1., std::max(1., best->length - 1)), k % 2 == 1}); c.frame->clearRoute(); c.stream(c.nav->at()); for (int i = 0; i < 20; i++) c.step(.05);
      // at the water: the nearest of 24 bearings
      double hold = 0, still = 0; for (double t = 0; t < 14; t += .05) { double bear = 0, least = 1e9; for (int b = 0; b < 24; b++) for (double r = 1; r < 40; r += 1) if (wet(c.rider->x + r * std::sin(b * M_PI / 12), c.rider->z + r * std::cos(b * M_PI / 12))) { if (r < least) { least = r; bear = b * M_PI / 12; } break; }
        const double turn = std::remainder(bear + (k % 4 - 1.5) * .35 - c.rider->heading, 2 * M_PI); c.rider->steer = least < 1e8 ? std::clamp(turn * 1.5, -1., 1.) : 0.; if (std::fabs(c.rider->steer) < .02) c.rider->steer = .02; c.step(.05); look(.05); edgeLeast = std::min(edgeLeast, edgeAt(c.rider->x, c.rider->z));
        if (c.rider->v < .3) { still += .05; if (still > .5 && still < .56) { stops++; const double d = edgeAt(c.rider->x, c.rider->z); far = std::max(far, d); if (d > 2) std::printf("    stopped %.1f m from any quay wall at %.1f,%.1f\n", d, c.rider->x, c.rider->z); } } else still = 0; hold += .05; }
      c.rider->steer = 0; Point a{c.rider->x, c.rider->z}; double t = 0, s2 = 0; for (; t < 60; t += .05) { c.step(.05); look(.05); if (std::hypot(c.rider->x - a.x, c.rider->z - a.z) > 3) { a = {c.rider->x, c.rider->z}; s2 = 0; } else { s2 += .05; longest = std::max(longest, s2); } if (std::fmod(t, 1.) < .05) walkers(); } if (s2 > 15) stuck++; }
    std::printf("%s: %.1f m from the place; in the water %.1f s; nearest to a wall's line %.2f m; stops %ld, farthest from a wall %.1f m; hands off: longest within 3 m %.1f s, stuck %.0f of 16; walkers seen %.0f, in the water %ld, within .45 m of a wall's line %ld\n", q.name, bd, inWater, edgeLeast, stops, far, longest, stuck, walkerS, walkWet, walkEdge); std::fflush(stdout);
    if (inWater > 0 || stuck > 0 || walkWet) bad++;
  }
  return bad;
}
