// pots.hpp — which pot stands where (owner's list G7): the pots of green_places.hpp (shops, cafes, balconies) and door_side.hpp (house doors, stoops) keep their places, which are already clear of doors,
// kerbs and paths; a share of them becomes one of pots_fine.hpp's sixteen pots with one of its twenty plants, by city and by what stands behind. A pair at a door is a pair of one kind.
#pragma once
#include <algorithm>
#include <cmath>
#include <cstdio>
#include <cstdlib>
#include <vector>
#include "furniture_fine.hpp"
#include "greens.hpp"
#include "tune.hpp"
namespace geo { namespace pots {
TUNE(double, POTS_OURS, 0.72);     // of the pots at shops, cafes and balconies: ours, the rest stay the scans
TUNE(double, POTS_DOORS, 0.85);    // of the pots at house doors: ours
TUNE(double, POTS_DEAD, 0.035);    // of all: the plant died
TUNE(double, POTS_PAIR, 5.0);      // m: two this near against one wall are a pair
struct Set { int pot, plant; fine::Tint tint; double k; };
struct Rnd { uint32_t s; double operator()() { s ^= s << 13; s ^= s >> 17; s ^= s << 5; return (s >> 8) / 16777216.0; } };
inline Rnd seeded(double x, double y, double z) { uint32_t h = (uint32_t)(int32_t)std::floor(x * 8) * 73856093u ^ (uint32_t)(int32_t)std::floor(z * 8) * 19349663u ^ (uint32_t)(int32_t)std::floor(y * 2) * 83492791u; h = (h ^ (h >> 15)) * 2246822519u; h ^= h >> 13; Rnd r{h | 1u}; r(); r(); return r; }
/** what: 0 beside a door or shop, 1 a long box on the pavement, 2 a balcony's box */
inline Set choose(bool classic, int what, Rnd& r) {
  using namespace fine::pot; static const fine::Tint GLAZE[7] = {{.09, .15, .25}, {.14, .25, .22}, {.06, .06, .07}, {.36, .14, .08}, {.20, .32, .16}, {.72, .66, .52}, {.20, .32, .38}}, BOX[4] = {{.05, .085, .065}, {.82, .81, .76}, {.05, .055, .06}, {.26, .30, .29}}, STEEL[4] = {{.05, .055, .06}, {.36, .20, .12}, {.20, .22, .23}, {.42, .43, .42}};
  struct P { int pot, plant; }; const auto of = [&](const std::vector<P>& v) { return v[std::min(v.size() - 1, (size_t)(r() * (double)v.size()))]; }; P p;
  if (what == 2) p = classic ? of({{ZINC_LONG, GERANIUM}, {CLAY_LONG, GERANIUM}, {ZINC_LONG, IVY}, {CLAY_LONG, PANSIES}, {ZINC_LONG, LAVENDER}, {CLAY_LONG, CYCLAMEN}}) : of({{CLAY_LONG, SUCCULENTS}, {ZINC_LONG, GRASS}, {CLAY_LONG, ROSEMARY}, {ZINC_LONG, PANSIES}, {CLAY_LONG, GERANIUM}});
  else if (what == 1) p = classic ? of({{STEEL_LONG, BAMBOO}, {STEEL_LONG, BALL}, {STEEL_LONG, LAVENDER}, {STEEL_LONG, HYDRANGEA}, {STEEL_LONG, GERANIUM}, {ORANGERY, OLIVE}, {ORANGERY, BAY}}) : of({{STEEL_LONG, GRASS}, {STEEL_LONG, BAMBOO}, {STEEL_LONG, AGAVE}, {STEEL_LONG, FERN}, {BARREL, CITRUS}, {CONCRETE_BOWL, SUCCULENTS}, {STEEL_LONG, ROSEMARY}});
  else p = classic ? of({{CLAY, BALL}, {CLAY, GERANIUM}, {CLAY, BAY}, {CLAY_JAR, OLIVE}, {CLAY_JAR, CITRUS}, {CLAY_JAR, LAVENDER}, {ZINC_BUCKET, LAVENDER}, {ZINC_BUCKET, TULIPS}, {ZINC_BUCKET, CYCLAMEN}, {ZINC_TALL, CONE}, {ZINC_TALL, OLIVE}, {ORANGERY, OLIVE}, {ORANGERY, BAY}, {ORANGERY, BALL}, {ORANGERY, CONE}, {URN, IVY}, {URN, GERANIUM}, {CLAY_BOWL, PANSIES}, {CLAY, HYDRANGEA}, {TIN, ROSEMARY}, {CONCRETE_CUBE, PALM}})
                 : of({{GLAZE_TALL, AGAVE}, {GLAZE_TALL, PALM}, {GLAZE_TALL, GRASS}, {GLAZE_TALL, BAMBOO}, {GLAZE_BULB, SUCCULENTS}, {GLAZE_BULB, FERN}, {GLAZE_BULB, HYDRANGEA}, {GLAZE_BULB, AGAVE}, {BARREL, CITRUS}, {BARREL, LAVENDER}, {BARREL, ROSEMARY}, {CONCRETE_BOWL, SUCCULENTS}, {CONCRETE_CUBE, AGAVE}, {CONCRETE_CUBE, OLIVE}, {CLAY, SUCCULENTS}, {CLAY, CITRUS}, {CLAY_BOWL, SUCCULENTS}, {TIN, SUCCULENTS}, {URN, FERN}, {ZINC_BUCKET, PANSIES}, {CLAY, GERANIUM}});
  Set s{p.pot, p.plant, {1, 1, 1}, .92 + .16 * r()}; const double c = r(); if (p.pot == ORANGERY) s.tint = BOX[(int)(c * 3.99)]; else if (p.pot == STEEL_LONG) s.tint = STEEL[(int)(c * 3.99)]; else if (p.pot == TIN) s.tint = c < .5 ? fine::Tint{.62, .10, .07} : fine::Tint{.12, .32, .17}; else s.tint = GLAZE[(int)(c * 6.99)]; if (r() < POTS_DEAD) s.plant = DEAD; return s;
}
/** the pot and what grows in it; yaw: its long side along the wall, its back to it */
inline void lay(std::vector<fine::Mark>& out, const Set& s, double x, double y, double z, double yaw, Rnd& r) {
  using namespace fine::pot; const Shape& q = SHAPE[s.pot]; const bool box = q.half > 0 || s.pot == ORANGERY || s.pot == CONCRETE_CUBE; const double c = std::cos(yaw), n = std::sin(yaw); out.push_back({fine::POT + s.pot, x, y, z, box ? yaw : r() * 6.283, s.tint, s.tint, s.k, s.k});
  const auto grow = [&](double dx, double w, double t) { const int pl = s.plant != DEAD && r() < .04 ? (int)DEAD : s.plant; const double v = .90 + .16 * r(); const fine::Tint one{1, 1, 1}; out.push_back({fine::PLANT + pl, x + dx * c * s.k, y + (q.soil - .004) * s.k, z - dx * n * s.k, r() * 6.283, one, one, t * v * (.92 + .16 * r()), w * v}); };
  if (q.half > 0) { const bool sill = q.half < .4; const double w = sill ? .62 : .92; const int k = sill ? 4 : 4; for (int i = 0; i < k; i++) grow(q.half * (2. * i + 1 - k) / k, w, sill ? .72 : .95); return; }
  const double w = std::min(1.75, std::max(.62, q.r / .185)); if (q.r > .3 && s.plant != CITRUS && s.plant != OLIVE) { for (int i = 0; i < 3; i++) { const double a = i * 2.094 + r(); const double h = q.r * .48; const double dx = std::cos(a) * h, dz = std::sin(a) * h; const size_t o = out.size(); grow(0, w * .62, .95); out[o].x += dx; out[o].z += dz; } return; } grow(0, s.plant == OLIVE || s.plant == BAY || s.plant == CITRUS || s.plant == BAMBOO || s.plant == PALM ? .75 + .25 * w : w, .80 + .20 * w);
}
struct Done { std::vector<std::array<double, 4>> at; std::vector<Set> set; };
inline Set pairOf(Done& d, bool classic, int what, double x, double y, double z, double yaw, Rnd& r) {   // the one beside it, if there is one
  for (size_t i = 0; i < d.at.size(); i++) if (std::hypot(d.at[i][0] - x, d.at[i][2] - z) < POTS_PAIR && std::fabs(d.at[i][1] - y) < .8 && (int)d.at[i][3] == what) return d.set[i]; const Set s = choose(classic, what, r); (void)yaw; d.at.push_back({x, y, z, (double)what}); d.set.push_back(s); return s;
}
/** after greens::places and greens::onBalconies: a share of the scanned pots taken away with what grew in them, ours in their stead. Returns how many */
inline int restyle(std::vector<fine::Mark>& m, bool classic) {
  using namespace greens; struct Spot { double x, y, z, yaw; int what; }; std::vector<Spot> s; const auto isPot = [](int k) { k -= fine::GREEN; return k >= PALM_POT && k <= BOX_C; };
  for (const auto& q : m) if (isPot(q.kind)) { bool near = false; for (const auto& o : s) near |= std::hypot(o.x - q.x, o.z - q.z) < .45 && std::fabs(o.y - q.y) < .5; if (!near) s.push_back({q.x, q.y, q.z, q.yaw, q.kind != fine::GREEN + BOX_A ? 0 : q.tall < .6 ? 2 : 1}); }
  std::vector<fine::Mark> add; std::vector<const Spot*> gone; Done done; for (const auto& o : s) { Rnd g = seeded(std::floor(o.x / 9) * 9, o.y, std::floor(o.z / 9) * 9); if (g() > POTS_OURS) continue; Rnd r = seeded(o.x, o.y, o.z); gone.push_back(&o); lay(add, pairOf(done, classic, o.what, o.x, o.y, o.z, o.yaw, r), o.x, o.y, o.z, o.yaw, r); }
  m.erase(std::remove_if(m.begin(), m.end(), [&](const fine::Mark& q) { const int k = q.kind - fine::GREEN; if (k < 0 || k >= WEED) return false; for (const Spot* o : gone) if (std::hypot(o->x - q.x, o->z - q.z) < (o->what == 1 ? .62 : .42) && q.y > o->y - .1 && q.y < o->y + 1.2) return true; return false; }), m.end()); m.insert(m.end(), add.begin(), add.end()); return (int)gone.size();
}
/** GP_POTROW=x,z: every pot and every plant in rows there, for a look at them (the first tile near it lays them) */
template <class H> inline void row(std::vector<fine::Mark>& m, const H& h, double tx, double tz) {
  static const char* e = std::getenv("GP_POTROW"); double x = 0, z = 0; if (!e || std::sscanf(e, "%lf,%lf", &x, &z) != 2 || std::hypot(tx - x, tz - z) > 1500) return; static bool done = false; if (done) return; done = true; using namespace fine::pot;
  for (int k = 0; k < 24; k++) { Rnd r = seeded(k * 3.1, 0, 7.7); const int pot = k < POTS_N ? k : (const int[]){CLAY, GLAZE_BULB, ZINC_TALL, GLAZE_TALL, CLAY, ORANGERY, CLAY_BOWL, GLAZE_BULB}[k - POTS_N], plant = (const int[]){GERANIUM, PANSIES, OLIVE, AGAVE, FERN, LAVENDER, CONE, CITRUS, SUCCULENTS, PALM, BAY, IVY, GRASS, GERANIUM, CYCLAMEN, ROSEMARY, BALL, HYDRANGEA, TULIPS, BAMBOO, DEAD, BALL, SUCCULENTS, HYDRANGEA}[k];
    const fine::Tint T[4] = {{.09, .15, .25}, {.14, .25, .22}, {.05, .085, .065}, {.36, .14, .08}}; const double px = x + (k % 8 - 3.5) * 1.25, pz = z + (k / 8) * 1.3; lay(m, {pot, plant, T[k % 4], 1}, px, h(px, pz) + .02, pz, 0, r); }
}
/** the pots at house doors and on stoops, one for one */
inline int doors(std::vector<fine::Mark>& m, bool classic) {
  std::vector<fine::Mark> add; Done done; int n = 0; for (auto& q : m) if (q.kind == fine::DOOR_POT || q.kind == fine::DOOR_BUSH) { Rnd g = seeded(std::floor(q.x / 9) * 9, 0, std::floor(q.z / 9) * 9); if (g() > POTS_DOORS) continue; Rnd r = seeded(q.x, q.y, q.z); Set s = pairOf(done, classic, 0, q.x, q.y, q.z, q.yaw, r); if (fine::pot::SHAPE[s.pot].r > .26) s.k *= .72; lay(add, s, q.x, q.y, q.z, q.yaw, r); q.kind = -1; n++; }
  m.erase(std::remove_if(m.begin(), m.end(), [](const fine::Mark& q) { return q.kind == -1; }), m.end()); m.insert(m.end(), add.begin(), add.end()); return n;
}
} }  // namespace geo::pots
