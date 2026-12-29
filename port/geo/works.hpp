// works.hpp — road works by rule (LOOK-NOTES.md 5, 6). Paris: ONLY in kerb bays, in a parked car's place. San Francisco has no kerb bays and its riders keep to the kerb: there on the kerb side of broad pavements (walkSide),
// clear of doors, garages, trees, furniture and mapped ways, 1.1 m left for walkers. A place so taken stays an occupied
// Stall (works > 0): traffic, planners and riders pass it as a parked car, the car is not drawn (cars_port.cpp). A set takes two bays in a row, a small one takes one. tests/works_test.cpp counts them.
#pragma once
#include "pot_places.hpp"
#include "city_roads.hpp"
#include "parking.hpp"
#include "tune.hpp"
namespace geo { namespace works {
TUNE(double, WK_SET, 0.018);         // of the kerb bays (that have a neighbour): the first of a whole set
TUNE(double, WK_SMALL, 0.075);       // of the others: a few cones, a skip, bags, a pallet, a plate
TUNE(double, WK_STEEP, 0.045); TUNE(double, WK_STEEP_SMALL, 0.09);   // no set, no small one where the street is steeper
TUNE(double, WK_SET_WALK, 0.05); TUNE(double, WK_SMALL_WALK, 0.10);   // the same of the 5 m steps along San Francisco's broad pavements (most fall out: driveways, trees)
TUNE(double, WK_WALK, 2.95); TUNE(double, WK_KERB, 0.18);   // m of pavement it takes; m from the kerb to the works
TUNE(double, WK_LINE, 1.25);         // m from the middle line of a street to any piece (the line that is ridden can lie half a metre beside it where streets meet)
TUNE(double, WK_ROOM, 26);           // m from a set to any other works
inline double draw(double id, unsigned salt) { uint32_t h = (uint32_t)(int64_t)id ^ (salt * 2654435761u); h ^= h >> 16; h *= 0x85ebca6bu; h ^= h >> 13; h *= 0xc2b2ae35u; h ^= h >> 16; return h / 4294967296.0; }
/** San Francisco: places on the kerb side of broad pavements, already chosen (works 1 or 3); needs pots::ready() of the tile */
template <class C> void walkSide(C& c, const std::string& key, std::vector<Stall>& st) {
  const size_t comma = key.find(','); const double tx = std::strtod(key.c_str(), nullptr), tz = std::strtod(key.c_str() + comma + 1, nullptr); const auto* l = c.edgesIn.find(key); if (!l) return; const pots::Keep& K = pots::keep();
  std::vector<std::pair<double, double>> at; const auto free = [&](double x, double z) { if (pots::bars(K, x, z, .1, false)) return false;
    for (int j = -1; j <= 1; j++) for (int i = -1; i <= 1; i++) { const std::string k = C::key(tx + i, tz + j); if (const auto* q = c.pointsIn.find(k)) for (const PackedFurniture& f : *q) if (std::hypot(f.x - x, f.z - z) < (f.kind == "busstop" ? 8 : f.kind == "crossing" ? 4 : 1.1)) return false;
      if (const auto* q = c.plantingsIn.find(k)) for (size_t n = 0; n + 1 < q->size(); n += 5) if (std::hypot((*q)[n] - x, (*q)[n + 1] - z) < 1.0) return false; } return true; };
  for (const PackedEdge& e : *l) { if (e.foot || e.bridge || e.tunnel || e.park || e.walk < WK_WALK || e.width < 6) continue; const auto p = unpackPoints(e.points); std::vector<CityPoint> pts; for (const auto& q : p) pts.push_back({q.x, q.z}); double L = 0; for (size_t i = 1; i < pts.size(); i++) L += std::hypot(pts[i].x - pts[i - 1].x, pts[i].z - pts[i - 1].z);
    const double s0 = c.cutback(e.a) + 5, s1 = L - c.cutback(e.b) - 5; for (int side = -1; side <= 1; side += 2) { int n = 0; for (double s = s0 + 3; s < s1 - 3; s += 5, n++) { const double id = (double)(uint32_t)(imul(e.id, 2654435761.0) ^ imul(n * 2 + (side > 0), 40503)); const bool set = draw(id, 11) < WK_SET_WALK; if (!set && draw(id, 23) >= WK_SMALL_WALK) continue;
      const LinePoint m = alongLine(pts, s); const double off = side * (e.width / 2 + WK_KERB + .80), half = set ? 5.0 : 2.1; if (s - half < s0 || s + half > s1) continue; Stall q; q.ux = m.ux; q.uz = m.uz; q.x = m.x - m.uz * off; q.z = m.z + m.ux * off; q.id = id; q.side = side; q.lift = .15; q.occupied = true; q.heading = std::atan2(m.ux, m.uz) + (e.oneway || side * c.profile->traffic.side < 0 ? 0 : M_PI);
      const LinePoint a = alongLine(pts, s - half), b = alongLine(pts, s + half); if (std::hypot(b.x - a.x, b.z - a.z) < 2 * half - .02) continue;   // (a bend)
      if (e.heights) { const auto y0 = heightOnEdge(e, a.x, a.z), y1 = heightOnEdge(e, b.x, b.z); if (y0 && y1) { q.y = (*y0 + *y1) / 2 + .15; q.grade = (*y1 - *y0) / (2 * half); } } if (std::fabs(q.grade.value_or(0)) > (set ? WK_STEEP : WK_STEEP_SMALL)) continue;
      bool ok = true; for (auto& o : at) if (std::hypot(o.first - q.x, o.second - q.z) < WK_ROOM) ok = false; for (double u = -half; ok && u <= half + .01; u += half / (set ? 7 : 3)) for (double w : {-.7, 0., .7}) if (!free(q.x + q.ux * u - q.uz * w, q.z + q.uz * u + q.ux * w)) { ok = false; break; } if (!ok) continue;
      at.push_back({q.x, q.z}); q.works = set ? 1 : 3; if (!set) { st.push_back(q); continue; } Stall r = q; q.run = 5.4; q.x -= q.ux * 2.7; q.z -= q.uz * 2.7; r.x += r.ux * 2.7; r.z += r.uz * 2.7; r.works = 2; r.id += 1; st.push_back(q); st.push_back(r); } } }
}
/** marks what is taken: works 1 and 2 a set's two bays, 3 a small one */
inline void claim(std::vector<Stall>& st) {
  std::vector<std::pair<double, double>> at; const auto clear = [&](const Stall& s, double r) { for (auto& q : at) if (std::hypot(q.first - s.x, q.second - s.z) < r) return false; return true; };
  for (size_t i = 0; i < st.size(); i++) { Stall& s = st[i]; if (!s.kerb || s.works || s.spare < 0 || std::fabs(s.grade.value_or(0)) > WK_STEEP || draw(s.id, 11) >= WK_SET || !clear(s, WK_ROOM)) continue;
    for (Stall& q : st) { if (!q.kerb || q.works || q.side != s.side) continue; const double dx = q.x - s.x, dz = q.z - s.z, a = dx * s.ux + dz * s.uz, o = dz * s.ux - dx * s.uz; if (a < 4.4 || a > 7.2 || std::fabs(o) > .15 || q.ux * s.ux + q.uz * s.uz < .999) continue; s.works = 1; q.works = 2; s.run = a; s.occupied = q.occupied = true; at.push_back({s.x, s.z}); break; } }
  for (Stall& s : st) if (s.kerb && !s.works && s.spare >= 0 && std::fabs(s.grade.value_or(0)) < WK_STEEP_SMALL && draw(s.id, 23) < WK_SMALL && clear(s, WK_ROOM)) { s.works = 3; s.occupied = true; at.push_back({s.x, s.z}); }
}
template <class H> void lay(std::vector<fine::Mark>& out, const std::vector<Stall>& st, bool rails, const H& height) {
  using namespace fine::works; for (const Stall& s : st) { if (s.works != 1 && s.works != 3) continue; const double mid = s.works == 1 ? s.run / 2 : 0, yaw = std::atan2(s.ux, s.uz);
    // a: m along the street from the middle; o: m towards the lane; t: turned
    const auto put = [&](int k, double a, double o, double t = 0, fine::Tint A = {1, 1, 1}, fine::Tint B = {1, 1, 1}) { const double u = a + mid, w = -s.side * o * (s.lift > 0 ? .8 : 1), x = s.x + s.ux * u - s.uz * w, z = s.z + s.uz * u + s.ux * w; fine::Mark m; m.kind = fine::WORKS + k; m.x = x; m.z = z; m.y = height(x, z) + s.lift; m.yaw = yaw + t; m.a = A; m.b = B;
      for (const auto& g : pots::keep().gates) if (pots::inGate(g, x, z, .3)) return; for (const auto& W : pots::keep().ways) { m.wide = 0; if (fence::wayOff(m, {W}) < (W.half < 1.7 ? .45 : std::max(-2.05, WK_LINE - W.half))) return; m.wide = 1; } out.push_back(m); };   // (a path that leaves the kerb here, a door on a narrow pavement: that piece stays away)
    const auto r = [&](unsigned k) { return draw(s.id, 40 + k); }; const int cone = rails ? CONE_LOW : CONE_TALL; const double Q = M_PI / 2, on = std::cos(s.heading - yaw) > 0 ? -1 : 1;   // on: the end traffic comes from
    const fine::Tint brick = rails ? fine::Tint{.36, .33, .29} : fine::Tint{.36, .13, .08}, loo = rails ? fine::Tint{.05, .20, .12} : r(9) < .5 ? fine::Tint{.04, .15, .36} : fine::Tint{.03, .24, .22};
    if (s.works == 1) { const double E = mid + 1.95; const bool hut = r(1) < .35; put(TRENCH, -.9 * on, -.12, 0); put(HEAP, (hut ? 1.55 : 1.75) * on, -.05, r(2) * 6.28); put(r(3) < .5 ? KERBS : BRICKS, 3.35 * on, -.15, .12 * (r(4) - .5), brick); if (hut) put(TOILET, -3.35 * on, -.3, -s.side * Q, loo);
      if (rails) { for (int k = 0; k < 4; k++) put(BARRIER_STEEL, -2.97 + 1.98 * k, .86, Q + .05 * (r(10 + k) - .5)); for (double e : {-1., 1.}) put(BARRIER_STEEL, e * E, -.05, .06 * (r(16) - .5)); for (int k = 0; k < 4; k++) put(TAPE, -3 + 2 * k, -.88, 0); }
      else { for (int k = 0; k < 5; k++) put(k & 1 ? cone : BARREL, -3.6 + 1.8 * k, .72, r(10 + k) * 6); for (double e : {-1., 1.}) { put(TRESTLE, e * E, .15, e < 0 ? M_PI : 0); } for (int k = 0; k < 3; k++) put(cone, -2.6 + 2.6 * k, -.80, r(20 + k)); }
      put(rails ? SIGN_TRIANGLE : SIGN_DIAMOND, (E + .42) * on, -.2, on < 0 ? M_PI : 0);
    } else { const double q = r(1); const int bar = rails ? BARRIER_STEEL : TRESTLE;
      if (q < .34) { put(bar, 1.5 * on, .1, (on < 0 ? M_PI : 0) + .3 * (r(2) - .5)); put(cone, .5 * on, .55, 1); put(cone, -.7 * on, .52, 2); if (r(3) < .6) put(cone, -1.7 * on, .3, 3); if (r(4) < .4) put(PLATE, -.6 * on, -.1); }
      else if (q < .54) { put(SKIP, 0, 0, 0, r(2) < .4 ? fine::Tint{.50, .27, .02} : r(2) < .7 ? fine::Tint{.42, .13, .04} : fine::Tint{.17, .25, .34}); for (double e : {-1., 1.}) put(cone, e * 2.05, .5, e); }
      else if (q < .72) { for (int k = 0; k < 2 + (r(2) < .5); k++) put(BAG, -1.1 + 1.12 * k, -.3 + .2 * r(5 + k), .4 * (r(8 + k) - .5), {1, 1, 1}, r(3) < .5 ? fine::Tint{.42, .33, .20} : fine::Tint{.24, .23, .22}); put(cone, 1.95 * on, .5, 2); if (r(4) < .5) put(cone, -1.95 * on, .5, 2); }
      else if (q < .86) { put(BRICKS, .75, -.2, .15 * (r(2) - .5), brick); put(r(3) < .5 ? KERBS : BRICKS, -.75, -.25, .15 * (r(4) - .5), brick); put(cone, 1.8, .55, 1); put(cone, -1.8, .55, 1); }
      else { put(PLATE, 0, -.05); put(cone, 1.75, .55, 0); put(cone, -1.75, .55, 0); put(bar, 1.95 * on, -.3, on < 0 ? M_PI : 0); } }
  }
}
} }  // namespace geo::works
