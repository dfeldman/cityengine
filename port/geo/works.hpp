// works.hpp — road works by rule (LOOK-NOTES.md 5, 6): they stand ONLY in kerb bays, in a parked car's place, so that lanes, doors, driveways and crossings stay as free as they are beside a parked car. A bay so taken stays an occupied
// Stall (works > 0): traffic, planners and riders pass it as a parked car, the car is not drawn (cars_port.cpp). A set takes two bays in a row, a small one takes one. tests/works_test.cpp counts them.
#pragma once
#include "furniture_fine.hpp"
#include "parking.hpp"
#include "tune.hpp"
namespace geo { namespace works {
TUNE(double, WK_SET, 0.009);         // of the kerb bays (that have a neighbour): the first of a whole set
TUNE(double, WK_SMALL, 0.022);       // of the others: a few cones, a skip, bags, a pallet, a plate
TUNE(double, WK_STEEP, 0.045); TUNE(double, WK_STEEP_SMALL, 0.09);   // no set, no small one where the street is steeper
TUNE(double, WK_ROOM, 26);           // m from a set to any other works
inline double draw(double id, unsigned salt) { uint32_t h = (uint32_t)(int64_t)id ^ (salt * 2654435761u); h ^= h >> 16; h *= 0x85ebca6bu; h ^= h >> 13; h *= 0xc2b2ae35u; h ^= h >> 16; return h / 4294967296.0; }
/** marks what is taken: works 1 and 2 a set's two bays, 3 a small one */
inline void claim(std::vector<Stall>& st) {
  std::vector<std::pair<double, double>> at; const auto clear = [&](const Stall& s, double r) { for (auto& q : at) if (std::hypot(q.first - s.x, q.second - s.z) < r) return false; return true; };
  for (size_t i = 0; i < st.size(); i++) { Stall& s = st[i]; if (!s.kerb || s.works || std::fabs(s.grade.value_or(0)) > WK_STEEP || draw(s.id, 11) >= WK_SET || !clear(s, WK_ROOM)) continue;
    for (Stall& q : st) { if (!q.kerb || q.works || q.side != s.side) continue; const double dx = q.x - s.x, dz = q.z - s.z, a = dx * s.ux + dz * s.uz, o = dz * s.ux - dx * s.uz; if (a < 4.4 || a > 7.2 || std::fabs(o) > .15 || q.ux * s.ux + q.uz * s.uz < .999) continue; s.works = 1; q.works = 2; s.run = a; s.occupied = q.occupied = true; at.push_back({s.x, s.z}); break; } }
  for (Stall& s : st) if (s.kerb && !s.works && std::fabs(s.grade.value_or(0)) < WK_STEEP_SMALL && draw(s.id, 23) < WK_SMALL && clear(s, WK_ROOM)) { s.works = 3; s.occupied = true; }
}
template <class H> void lay(std::vector<fine::Mark>& out, const std::vector<Stall>& st, bool paris, const H& height) {
  using namespace fine::works; for (const Stall& s : st) { if (s.works != 1 && s.works != 3) continue; const double mid = s.works == 1 ? s.run / 2 : 0, yaw = std::atan2(s.ux, s.uz);
    // a: m along the street from the middle; o: m towards the lane; t: turned
    const auto put = [&](int k, double a, double o, double t = 0, fine::Tint A = {1, 1, 1}, fine::Tint B = {1, 1, 1}) { const double u = a + mid, w = -s.side * o, x = s.x + s.ux * u - s.uz * w, z = s.z + s.uz * u + s.ux * w; fine::Mark m; m.kind = fine::WORKS + k; m.x = x; m.z = z; m.y = height(x, z); m.yaw = yaw + t; m.a = A; m.b = B; out.push_back(m); };
    const auto r = [&](unsigned k) { return draw(s.id, 40 + k); }; const int cone = paris ? CONE_P : CONE_SF; const double Q = M_PI / 2, on = std::cos(s.heading - yaw) > 0 ? -1 : 1;   // on: the end traffic comes from
    const fine::Tint brick = paris ? fine::Tint{.36, .33, .29} : fine::Tint{.36, .13, .08}, loo = paris ? fine::Tint{.05, .20, .12} : r(9) < .5 ? fine::Tint{.04, .15, .36} : fine::Tint{.03, .24, .22};
    if (s.works == 1) { const double E = mid + 1.95; const bool hut = r(1) < .35; put(TRENCH, -.9 * on, -.12, 0); put(HEAP, (hut ? 1.55 : 1.75) * on, -.05, r(2) * 6.28); put(r(3) < .5 ? KERBS : BRICKS, 3.35 * on, -.15, .12 * (r(4) - .5), brick); if (hut) put(TOILET, -3.35 * on, -.3, -s.side * Q, loo);
      if (paris) { for (int k = 0; k < 4; k++) put(BARRIER_P, -2.97 + 1.98 * k, .86, Q + .05 * (r(10 + k) - .5)); for (double e : {-1., 1.}) put(BARRIER_P, e * E, -.05, .06 * (r(16) - .5)); for (int k = 0; k < 4; k++) put(TAPE, -3 + 2 * k, -.88, 0); }
      else { for (int k = 0; k < 5; k++) put(k & 1 ? cone : BARREL, -3.6 + 1.8 * k, .72, r(10 + k) * 6); for (double e : {-1., 1.}) { put(TRESTLE, e * E, .15, e < 0 ? M_PI : 0); } for (int k = 0; k < 3; k++) put(cone, -2.6 + 2.6 * k, -.80, r(20 + k)); }
      put(paris ? SIGN_P : SIGN_SF, (E + .42) * on, -.2, on < 0 ? M_PI : 0);
    } else { const double q = r(1); const int bar = paris ? BARRIER_P : TRESTLE;
      if (q < .34) { put(bar, 1.5 * on, .1, (on < 0 ? M_PI : 0) + .3 * (r(2) - .5)); put(cone, .5 * on, .55, 1); put(cone, -.7 * on, .62, 2); if (r(3) < .6) put(cone, -1.7 * on, .3, 3); if (r(4) < .4) put(PLATE, -.6 * on, -.1); }
      else if (q < .54) { put(SKIP, 0, 0, 0, r(2) < .4 ? fine::Tint{.50, .27, .02} : r(2) < .7 ? fine::Tint{.05, .16, .10} : fine::Tint{.07, .12, .22}); for (double e : {-1., 1.}) put(cone, e * 2.05, .6, e); }
      else if (q < .72) { for (int k = 0; k < 2 + (r(2) < .5); k++) put(BAG, -1.1 + 1.12 * k, -.3 + .2 * r(5 + k), .4 * (r(8 + k) - .5), {1, 1, 1}, r(3) < .5 ? fine::Tint{.42, .33, .20} : fine::Tint{.24, .23, .22}); put(cone, 1.95 * on, .6, 2); if (r(4) < .5) put(cone, -1.95 * on, .6, 2); }
      else if (q < .86) { put(BRICKS, .75, -.2, .15 * (r(2) - .5), brick); put(r(3) < .5 ? KERBS : BRICKS, -.75, -.25, .15 * (r(4) - .5), brick); put(cone, 1.8, .55, 1); put(cone, -1.8, .55, 1); }
      else { put(PLATE, 0, -.05); put(cone, 1.75, .55, 0); put(cone, -1.75, .55, 0); put(bar, 1.95 * on, -.3, on < 0 ? M_PI : 0); } }
  }
}
} }  // namespace geo::works
