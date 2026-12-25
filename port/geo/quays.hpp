// quays.hpp — port of src/render/quays.ts (the Seine's quays: parapets, bouquinistes, the shipped quay walls, plages, the river outline's wall).
// Line-by-line, `// quays.ts:<line>`; same names as the TS. The TileLayer `quaysLayer(...)` of the TS is `QuaysLayer`; `build()` = buildQuays run to the end
// (the generator's pauses only time-slice, they change no geometry). Output: the tile's meshes, children after their parent (see layers.hpp).
#pragma once
#include <cstring>
#include "tune.hpp"
#include <algorithm>
#include <cmath>
#include <map>
#include <optional>
#include <set>
#include <string>
#include <vector>
#include "city_state.hpp"
#include "layers.hpp"
#include "mesh_builder.hpp"
#include "js_trig.hpp"
#include "package.hpp"
#include "quay_cut.hpp"
#include "wall_ground.hpp"

namespace geo {
namespace quays {

using Rgb = std::array<double, 3>;
TUNE(double, FIXED, 0);
constexpr Rgb STONE{0.72, 0.66, 0.56};
constexpr Rgb CAP{0.76, 0.7, 0.6};
constexpr Rgb GREEN{0.13, 0.29, 0.2};
constexpr Rgb BERGE_WALL{0.74, 0.68, 0.57};
constexpr Rgb STEP_RENDER{0.66, 0.62, 0.54}, STEP_CONCRETE{0.6, 0.59, 0.56};   // unmapped walls (step_walls.hpp): rendered stone, concrete
TUNE(double, STEP_SINK, 0.8);   // they go this far under their foot: the ground there is not as level as a quay
constexpr Rgb STONE_TOP{0.36, 0.34, 0.29};
constexpr Rgb CORDON{0.58, 0.53, 0.44};
TUNE(double, QW_CORDON_OUT, 0.15); TUNE(double, QW_CORDON_H, 0.35);
constexpr Rgb STAIN{0.4, 0.38, 0.33};
TUNE(double, QW_STAIN_H, 1.2);
constexpr double QW_COPING_HW = 0.32, QW_COPING_H = 0.16;
constexpr Rgb SETTS{0.56, 0.55, 0.53};
TUNE(double, ASHLAR, 1); TUNE(double, SETT, 22);
constexpr Rgb PAVE{0.4, 0.38, 0.35};
TUNE(double, BERGE_TOP_FALL, 0.8); TUNE(double, BERGE_FOOT_FLAT, 0.12); TUNE(double, BERGE_MIN_DROP, 2); TUNE(double, BERGE_WALL_INSET, 0.3); TUNE(double, BERGE_MAX_SLOPE, 15);
TUNE(double, BERGE_REACH, 45);
constexpr double BERGE_MIN_RUN = 16, BERGE_MIN_GAP = 24;
constexpr double QUAY_STEP_WINDOW = 2 * (BERGE_MIN_RUN + BERGE_MIN_GAP);
constexpr double BERGE_STAIR_PITCH = 90, BERGE_STAIR_W = 1.8, BERGE_STAIR_RISE = 0.17, BERGE_STAIR_TREAD = 0.32;
constexpr double BERGE_TREE_PITCH = 40, BERGE_TREE_MIN_W = 9, BERGE_TREE_SHARE = 0.45;
constexpr double BERGE_TREE_H[2] = {11, 16};
TUNE(bool, PLAGES, true);
constexpr double PLAGES_X0 = 650, PLAGES_X1 = 1950, PLAGES_W = 4.5, PARASOL_PITCH = 7;
constexpr Rgb SAND{0.86, 0.76, 0.55};
constexpr Rgb PARASOLS[4] = {{0.95, 0.95, 0.92}, {0.2, 0.45, 0.8}, {0.95, 0.75, 0.2}, {0.9, 0.35, 0.3}};
TUNE(double, BERGE_APRON, 14);
TUNE(bool, BERGE_BOXES, false);
inline const double &QW_THICK = WG_THICK, &QW_DECK_TOE = WG_TOE; constexpr double QW_CAP_UP = 0.08;
TUNE(double, QW_STRAY_PROBE, 3); TUNE(double, QW_STRAY_LEVEL, 0.5); TUNE(double, QW_STRAY_RISE, 2);
TUNE(double, QW_CAP_T, 0.3);
TUNE(double, QW_CAP_PROUD, 0.04); TUNE(double, QW_CAP_SINK, 0.1);
TUNE(bool, QW_CAP_WIDE, false);
TUNE(double, QW_OVERLAP, 0.02);
TUNE(bool, QW_MITRE, true);
TUNE(double, QW_MITRE_MAX, 2);
TUNE(bool, QW_SLOPE, true);
TUNE(double, QW_SLOPE_MAX, 1.5);
TUNE(double, QW_PARAPET_IN, 0.3); TUNE(double, QW_PARAPET_DROP, 3.2); TUNE(double, QW_SHELF_PROBE, 3); TUNE(double, QW_TREE_OUT, 5); TUNE(double, QW_TREE_CLEAR, 1.5);
TUNE(double, QW_FIND, 0.5); TUNE(double, QW_RING_SKIP, 25); TUNE(double, QW_FACING, 0.5);
TUNE(double, WALL_TOP_REACH, 2.5);
TUNE(double, RING_BAND, 8);

// quays.ts:180
inline double hash01(double a, double b) {
  int32_t h = imul((double)(toInt32(a) ^ (int32_t)0x9e3779b9u), (double)(int32_t)0x85ebca6bu) ^ imul((double)(toInt32(b) ^ (int32_t)0xc2b2ae35u), (double)(int32_t)0x27d4eb2fu);
  h = imul((double)(h ^ (int32_t)((uint32_t)h >> 15)), (double)(int32_t)0x2c1b3c6du);
  return (double)((uint32_t)(h ^ (int32_t)((uint32_t)h >> 13))) / 4294967296.0;
}

inline bool isBookseller(const std::string& n) {
  static const std::set<std::string> B = {"Quai de l'H\xc3\xb4tel de Ville", "Quai des C\xc3\xa9lestins", "Quai de Gesvres", "Quai de la M\xc3\xa9gisserie",
    "Quai du Louvre", "Quai de la Tournelle", "Quai de Montebello", "Quai Saint-Michel", "Quai des Grands Augustins", "Quai de Conti", "Quai Malaquais", "Quai Voltaire"};
  return B.count(n) > 0;
}
// /^Voie Georges[- ]Pompidou$/
inline bool plagesName(const std::string& n) { return n == "Voie Georges Pompidou" || n == "Voie Georges-Pompidou"; }

// quays.ts:141 wallJoints: piece i's run-on past a and b and its top at a and b are out[4i .. 4i+3]
inline std::vector<double> wallJoints(const std::vector<QuayWall>& ws) {
  using K = std::pair<long long, long long>;
  auto key = [](double x, double z) { return K{(long long)jsRound(x * 5), (long long)jsRound(z * 5)}; };
  std::map<K, std::vector<size_t>> at;
  for (size_t i = 0; i < ws.size(); i++) for (const K& k : {key(ws[i].ax, ws[i].az), key(ws[i].bx, ws[i].bz)}) at[k].push_back(i);
  std::vector<double> out(ws.size() * 4);
  auto topAt = [&](size_t wi, double x, double z) -> double {
    const QuayWall& w = ws[wi];
    if (!QW_SLOPE) return w.top;
    double sum = 0; size_t n = 0;
    auto f = at.find(key(x, z));
    if (f != at.end()) for (size_t vi : f->second) if (vi != wi && std::fabs(ws[vi].top - w.top) <= QW_SLOPE_MAX) { sum = sum + ws[vi].top; n++; }
    return n ? (w.top + sum / (double)n) / 2 : w.top;
  };
  for (size_t i = 0; i < ws.size(); i++) {
    const QuayWall& w = ws[i];
    const double len = jsOr1(jsHypot({w.bx - w.ax, w.bz - w.az})), ux = (w.bx - w.ax) / len, uz = (w.bz - w.az) / len;
    const double thick = QW_THICK + (w.parapet ? QW_DECK_TOE : 0);
    auto ext = [&](double x, double z) -> double {
      double best = 0;
      auto f = at.find(key(x, z));
      if (f != at.end()) for (size_t oi : f->second) {
        if (oi == i) continue;
        const QuayWall& o = ws[oi];
        const double ol = jsOr1(jsHypot({o.bx - o.ax, o.bz - o.az})), c = std::fabs(((o.bx - o.ax) * ux + (o.bz - o.az) * uz) / ol);
        const double half = std::acos(std::min(1.0, c)) / 2;
        best = jsMax(best, jsMin(QW_MITRE_MAX, thick * std::tan(half)));
      }
      return QW_OVERLAP + best;
    };
    out[4 * i] = QW_MITRE ? ext(w.ax, w.az) : QW_OVERLAP;
    out[4 * i + 1] = QW_MITRE ? ext(w.bx, w.bz) : QW_OVERLAP;
    out[4 * i + 2] = topAt(i, w.ax, w.az);
    out[4 * i + 3] = topAt(i, w.bx, w.bz);
  }
  return out;
}

// quays.ts:191 WallIndex
struct WallIndex {
  const std::vector<QuayWall>* ws = nullptr;
  std::vector<double> joints;
  static constexpr double C = 25;
  std::map<std::pair<long long, long long>, std::vector<size_t>> m;
  explicit WallIndex(const std::vector<QuayWall>& walls) : ws(&walls), joints(wallJoints(walls)) {
    for (size_t i = 0; i < walls.size(); i++) {
      const QuayWall& w = walls[i];
      for (long long cx = (long long)std::floor((std::min(w.ax, w.bx) - QW_FIND) / C); cx <= (long long)std::floor((std::max(w.ax, w.bx) + QW_FIND) / C); cx++)
        for (long long cz = (long long)std::floor((std::min(w.az, w.bz) - QW_FIND) / C); cz <= (long long)std::floor((std::max(w.az, w.bz) + QW_FIND) / C); cz++)
          m[{cx, cz}].push_back(i);
    }
  }
  std::array<double, 4> ends(size_t i) const { return {joints[4 * i], joints[4 * i + 1], joints[4 * i + 2], joints[4 * i + 3]}; }
  // the wall within QW_FIND of x,z whose high side faces back along (dx, dz), the way out from the street
  const QuayWall* near(double x, double z, double dx, double dz) const {
    auto f = m.find({(long long)std::floor(x / C), (long long)std::floor(z / C)});
    if (f == m.end()) return nullptr;
    for (size_t i : f->second) {
      const QuayWall& w = (*ws)[i];
      const double vx = w.bx - w.ax, vz = w.bz - w.az, L2 = jsOr1(vx * vx + vz * vz), L = std::sqrt(L2);
      const double t = ((x - w.ax) * vx + (z - w.az) * vz) / L2;
      if (t < 0 || t > 1) continue;
      if (jsHypot({w.ax + vx * t - x, w.az + vz * t - z}) > QW_FIND) continue;
      if (-(vz * dx - vx * dz) / L < QW_FACING) continue;
      return &w;
    }
    return nullptr;
  }
  // the pieces whose middles lie in the rect (by index, in the shipped order)
  std::vector<size_t> inRect(const Rect& r) const {
    std::set<size_t> got;
    for (long long cx = (long long)std::floor(r.x0 / C); cx <= (long long)std::floor(r.x1 / C); cx++)
      for (long long cz = (long long)std::floor(r.z0 / C); cz <= (long long)std::floor(r.z1 / C); cz++) {
        auto f = m.find({cx, cz});
        if (f == m.end()) continue;
        for (size_t i : f->second) { const QuayWall& w = (*ws)[i]; const double x = (w.ax + w.bx) / 2, z = (w.az + w.bz) / 2; if (x >= r.x0 && x < r.x1 && z >= r.z0 && z < r.z1) got.insert(i); }
      }
    return std::vector<size_t>(got.begin(), got.end());  // (sorted by index: the TS sorts by shipped order)
  }
};

// quays.ts:250 ringTest: `inside` for one ring, its edges binned by z band
struct RingTest {
  std::vector<XZ> ring;
  double z0 = INFINITY, z1 = -INFINITY;
  int nb = 1;
  std::vector<std::vector<int>> bands;
  explicit RingTest(std::vector<XZ> r) : ring(std::move(r)) {
    for (const XZ& q : ring) { z0 = jsMin(z0, q.z); z1 = jsMax(z1, q.z); }
    nb = (int)std::max(1.0, std::ceil((z1 - z0) / RING_BAND) + 1);
    bands.assign((size_t)nb, {});
    for (size_t i = 0, j = ring.size() - 1; i < ring.size(); j = i++) {
      const long long lo = (long long)std::floor((std::min(ring[i].z, ring[j].z) - z0) / RING_BAND), hi = (long long)std::floor((std::max(ring[i].z, ring[j].z) - z0) / RING_BAND);
      for (long long b = lo; b <= hi; b++) { bands[(size_t)b].push_back((int)i); bands[(size_t)b].push_back((int)j); }
    }
  }
  bool operator()(double x, double z) const {
    const double bf = std::floor((z - z0) / RING_BAND);
    if (bf < 0 || bf >= nb) return false;
    const auto& E = bands[(size_t)bf];
    bool o = false;
    for (size_t k = 0; k < E.size(); k += 2) {
      const XZ& ri = ring[(size_t)E[k]]; const XZ& rj = ring[(size_t)E[k + 1]];
      if ((ri.z > z) != (rj.z > z) && x < ((rj.x - ri.x) * (z - ri.z)) / (rj.z - ri.z) + ri.x) o = !o;
    }
    return o;
  }
};

struct Water {
  std::vector<XZ> ring; std::vector<std::vector<XZ>> holes;
  double x0, x1, z0, z1, level;
  std::shared_ptr<RingTest> inRing; std::vector<std::shared_ptr<RingTest>> inHole;
  bool wet(double x, double z) const {
    if (!(*inRing)(x, z)) return false;
    for (const auto& h : inHole) if ((*h)(x, z)) return false;
    return true;
  }
};

inline std::vector<XZ> unpack(const Flat& f) { return unpackPoints(f); }

// quays.ts:318 prepareWater
inline std::vector<Water> prepareWater(const std::vector<WaterBody>& bodies, Terrain& terrain, double drop) {
  const auto levels = waterLevels(bodies, [&](double x, double z) { return terrain.heightAt(x, z); }, drop);
  std::vector<Water> out;
  for (size_t k = 0; k < bodies.size(); k++) {
    Water w;
    w.ring = unpack(bodies[k].ring);
    w.x0 = INFINITY; w.x1 = -INFINITY; w.z0 = INFINITY; w.z1 = -INFINITY;
    for (const XZ& q : w.ring) { w.x0 = jsMin(w.x0, q.x); w.x1 = jsMax(w.x1, q.x); w.z0 = jsMin(w.z0, q.z); w.z1 = jsMax(w.z1, q.z); }
    for (const Flat& h : bodies[k].holes) w.holes.push_back(unpack(h));
    w.inRing = std::make_shared<RingTest>(w.ring);
    for (const auto& h : w.holes) w.inHole.push_back(std::make_shared<RingTest>(h));
    w.level = levels[k];
    out.push_back(std::move(w));
  }
  return out;
}

struct Planting { double x, z, height, spin; bool park = false; };

TUNE(bool, WALL_SAYS, true);   // (port) a wall's faces carry what they are and their height over its foot in their uv (shaders/quay.gdshaderinc): 200 dry wall, 260 wet wall, 320 dressed stone
// quays.ts:273 boxAt
inline void boxAt(MeshBuilder& out, XZ p, double y, double ux, double uz, double hl, double hw, double h, const Rgb& c, double sid = FIXED, const Rgb* top = nullptr, double rise = 0, bool whole = false, double what = 0, double foot = 0) {
  const double vx = -uz, vz = ux;
  auto corner = [&](double a, double b, double yy) -> V3 { return {p.x + ux * a * hl + vx * b * hw, yy + (yy > y || whole ? rise * a : 0), p.z + uz * a * hl + vz * b * hw}; };
  const std::array<V2, 4> uv = {V2{0, 0}, V2{1, 0}, V2{1, 1}, V2{0, 1}};
  struct S { double a0, b0, a1, b1; V3 n; };
  const S sides[4] = {{1, -1, 1, 1, {ux, 0, uz}}, {-1, 1, -1, -1, {-ux, 0, -uz}}, {1, 1, -1, 1, {vx, 0, vz}}, {-1, -1, 1, -1, {-vx, 0, -vz}}};
  const bool says = WALL_SAYS && what > 0; const std::array<V2, 4> hv = {V2{what, y - foot}, V2{what, y - foot}, V2{what, y + h - foot}, V2{what, y + h - foot}}, tv = {V2{what, h}, V2{what, h}, V2{what, h}, V2{what, h}};
  for (const S& s : sides) out.quad({corner(s.a0, s.b0, y), corner(s.a1, s.b1, y), corner(s.a1, s.b1, y + h), corner(s.a0, s.b0, y + h)}, s.n, says ? hv : uv, c, sid);
  const Rgb& tc = top ? *top : c;
  out.quad({corner(-1, 1, y + h), corner(1, 1, y + h), corner(1, -1, y + h), corner(-1, -1, y + h)}, {0, 1, 0}, says ? tv : uv, tc, sid);
}

// the layer (quays.ts:290 quaysLayer): prepared once for the whole bake, built per tile
struct QuaysLayer {
  Terrain* terrain;
  double drop;
  std::set<std::string> lq; bool hasLq = false;
  std::unique_ptr<WallIndex> walls;
  std::vector<Water> water;
  const std::map<std::string, std::vector<QuayWall>>* steps = nullptr;   // (port) the unmapped walls by tile (City::stepWalls, step_walls.hpp)

  QuaysLayer(Terrain& t, const std::vector<WaterBody>& bodies, double drop_, const Json& lowerQuays, const std::vector<QuayWall>& quayWalls) : terrain(&t), drop(drop_) {
    if (lowerQuays.type == Json::Arr) { hasLq = true; for (const Json& j : lowerQuays.a) lq.insert(j.s); }
    if (!quayWalls.empty()) walls.reset(new WallIndex(quayWalls));
    water = prepareWater(bodies, t, drop);
  }

  // the tile's meshes (buildSteps run to the end); `trees` receives the lower quays' plantings
  std::vector<TileMesh> build(const Near& near, const Rect& rect, std::vector<Planting>& trees) {
    const std::string name = "quays:" + near.key;
    auto made = buildQuays(near.tile->edges, rect, name, near.edges, trees);
    if (static const char* men = std::getenv("GP_MAN"); men) {   // "x,z;x,z;…": a figure 1.75 m high on the ground there, to judge a wall by (tests and pictures only)
      MeshBuilder b; for (const char* q = men; q && *q;) { double x = 0, z = 0; if (std::sscanf(q, "%lf,%lf", &x, &z) == 2 && x >= rect.x0 && x < rect.x1 && z >= rect.z0 && z < rect.z1) { const double g = terrain->heightAt(x, z); boxAt(b, {x, z}, g, 1, 0, .13, .13, .85, {.1, .15, .5}); boxAt(b, {x, z}, g + .85, 1, 0, .2, .2, .62, {.7, .08, .06}); boxAt(b, {x, z}, g + 1.5, 1, 0, .1, .1, .25, {.75, .55, .45}); } q = std::strchr(q, ';'); if (q) q++; }
      if (!b.indices.empty()) made.push_back({name + ":man", 0, "cartoonQuay", std::move(b)}); }
    return made;
  }

 private:
  struct Mouth { std::vector<XZ> p; double r; };
  struct Step { double mx, mz, ux, uz, l, run; double side; double edge, top, foot, drop; bool berge; bool hasWall = false; double wo = 0, wtop = 0, toe = 0; };

  std::vector<TileMesh> buildQuays(const std::vector<PackedEdge>& edges, const Rect& rect, const std::string& name, const std::vector<const PackedEdge*>& around, std::vector<Planting>& trees) {
    std::vector<TileMesh> res;
    if (water.empty()) return res;
    const WallIndex* wi = walls.get();
    std::vector<Mouth> mouths;
    for (const PackedEdge* ep : around) {
      const PackedEdge& e = *ep;
      if (!e.bridge && !e.ramp) continue;
      if (e.bridge && e.tunnel) continue;
      mouths.push_back({unpack(e.points), e.width / 2 + (e.foot ? 0.5 : e.walk + 0.5)});
    }
    auto inMouth = [&](double x, double z) -> bool {
      for (const Mouth& m : mouths) {
        for (size_t i = 1; i < m.p.size(); i++) {
          const XZ &a = m.p[i - 1], &b = m.p[i];
          const double dx = b.x - a.x, dz = b.z - a.z;
          const double t = jsMax(0, jsMin(1, ((x - a.x) * dx + (z - a.z) * dz) / jsOr1(dx * dx + dz * dz)));
          if (jsHypot({a.x + dx * t - x, a.z + dz * t - z}) < m.r) return true;
        }
      }
      return false;
    };
    auto mine = [&](double x, double z) { return x >= rect.x0 && x < rect.x1 && z >= rect.z0 && z < rect.z1; };
    auto wet = [&](double x, double z) -> bool {
      for (const Water& w : water) if (x >= w.x0 && x <= w.x1 && z >= w.z0 && z <= w.z1 && w.wet(x, z)) return true;
      return false;
    };
    MeshBuilder out, seam;
    double metres = 0;
    for (const PackedEdge& e : edges) {
      if (!e.name || e.name->empty() || !(e.name->compare(0, 5, "Quai ") == 0 || (hasLq && lq.count(*e.name))) || e.foot || e.bridge || e.tunnel) continue;
      const std::vector<XZ> pts = unpack(e.points);
      const double d = e.width / 2 + e.walk + 0.15;
      const bool books = isBookseller(*e.name);
      std::vector<Step> steps;
      double run = 0;
      for (size_t i = 1; i < pts.size(); i++) {
        const XZ &a = pts[i - 1], &b = pts[i];
        const double seg = jsHypot({b.x - a.x, b.z - a.z});
        if (seg < 0.1) continue;
        const double ux = (b.x - a.x) / seg, uz = (b.z - a.z) / seg;
        const double step = 2;
        for (double s = 0; s < seg - 1e-6; s += step) {
          const double l = jsMin(step, seg - s);
          const double mx = a.x + ux * (s + l / 2), mz = a.z + uz * (s + l / 2);
          run += l;
          if (mx < rect.x0 - QUAY_STEP_WINDOW || mx > rect.x1 + QUAY_STEP_WINDOW || mz < rect.z0 - QUAY_STEP_WINDOW || mz > rect.z1 + QUAY_STEP_WINDOW) {
            steps.push_back({mx, mz, ux, uz, l, run, 0, INFINITY, -1, -1, 0, false});
            continue;
          }
          double side = 0, edge = INFINITY;
          for (double sd : {-1.0, 1.0}) {
            for (double o = d; o <= d + BERGE_REACH; o += 1) {
              if (wet(mx - uz * sd * o, mz + ux * sd * o)) { if (o < edge) { edge = o; side = sd; } break; }
            }
          }
          double top = -1, foot = -1, dropv = 0; bool berge = false;
          if (side != 0) {
            auto at = [&](double o) { return terrain->heightAt(mx - uz * side * o, mz + ux * side * o); };
            const double street = at(d);
            for (double o = d; o < jsMin(edge, d + BERGE_REACH); o += 1) if (at(o) < street - BERGE_TOP_FALL) { top = o; break; }
            if (top > 0) {
              foot = top;
              while (foot + 1 < edge && foot - top < BERGE_MAX_SLOPE && at(foot) - at(foot + 1) > BERGE_FOOT_FLAT) foot += 1;
              dropv = street - at(foot);
              berge = dropv >= BERGE_MIN_DROP && (!hasLq || lq.count(*e.name));
            }
          }
          if (inMouth(mx, mz) || (top > 0 && inMouth(mx - uz * side * top, mz + ux * side * top))) berge = false;
          Step st{mx, mz, ux, uz, l, run, side, edge, top, foot, dropv, berge};
          if (wi && side != 0) {
            st.berge = false;
            for (double o = d; o < jsMin(edge + 2, d + BERGE_REACH) && !st.hasWall; o += 0.5) {
              const QuayWall* w = wi->near(mx - uz * side * o, mz + ux * side * o, -uz * side, ux * side);
              if (w) { st.hasWall = true; st.wo = o; st.wtop = w->top; if (quaycut::on() && w->parapet) st.toe = quaycut::FACE; }
            }
          }
          steps.push_back(st);
        }
      }
      // pass 2
      auto flip = [&](bool want, double min) {
        for (size_t i = 0; i < steps.size();) {
          if (steps[i].berge == want) { i++; continue; }
          size_t j = i; double len = 0;
          while (j < steps.size() && steps[j].berge != want) { len += steps[j].l; j++; }
          const bool inner = i > 0 && j < steps.size();
          if (len < min && (!want || inner)) for (size_t k = i; k < j; k++) {
            Step& st = steps[k];
            if (st.side == 0 || (want && inMouth(st.mx, st.mz))) continue;
            if (want) {
              const Step& nb = (double)(k - i) < (double)(j - k) ? steps[i - 1] : steps[j];
              if (st.top <= 0 || st.drop < BERGE_MIN_DROP) { st.top = nb.top; st.foot = jsMin(nb.foot, st.edge - 1.5); st.drop = nb.drop; }
              if (st.foot <= st.top) continue;
            }
            st.berge = want;
          }
          i = j;
        }
      };
      flip(true, BERGE_MIN_GAP);
      flip(false, BERGE_MIN_RUN);
      for (const Step& st : steps) {
        const double mx = st.mx, mz = st.mz, ux = st.ux, uz = st.uz, l = st.l, side = st.side, edge = st.edge, top = st.top, foot = st.foot;
        run = st.run;
        if (!mine(mx, mz)) continue;
        if (side == 0) continue;
        double off = jsMax(d, edge - 1);
        auto at = [&](double o) { return terrain->heightAt(mx - uz * side * o, mz + ux * side * o); };
        const double street = at(d);
        double capY = NAN;
        if (st.hasWall) { off = st.wo - QW_PARAPET_IN + (st.toe > 0 ? st.toe + .06 : 0); capY = st.wtop + (quaycut::on() ? -0.07 : QW_CAP_UP); }
        if (st.berge) {
          const double footY = street - st.drop;
          const double wall = foot - BERGE_WALL_INSET;
          const double c0 = top - 1.5;
          capY = street + 0.12;
          const double mid = (c0 + wall) / 2;
          const XZ hc{mx - uz * side * mid, mz + ux * side * mid};
          if (!inMouth(hc.x, hc.z)) {
            const XZ wp{mx - uz * side * (wall - 0.3), mz + ux * side * (wall - 0.3)};
            boxAt(out, wp, footY - 0.3, ux, uz, l / 2 + 0.02, 0.3, capY - footY + 0.3, BERGE_WALL, ASHLAR, &STONE_TOP, 0, false, 200, footY);
            if (std::floor(st.run / BERGE_STAIR_PITCH) != std::floor((st.run - l) / BERGE_STAIR_PITCH)) {
              const double n = std::ceil((capY - footY) / BERGE_STAIR_RISE);
              const double so = wall + BERGE_STAIR_W / 2;
              for (double k = 0; k < n; k++) {
                const double along = (k - n) * BERGE_STAIR_TREAD;
                const XZ sp{mx - uz * side * so + ux * along, mz + ux * side * so + uz * along};
                boxAt(out, sp, footY - 0.1, ux, uz, BERGE_STAIR_TREAD / 2, BERGE_STAIR_W / 2, (k + 1) * (capY - footY) / n + 0.1, BERGE_WALL, ASHLAR, &STONE_TOP, 0, false, 320);
              }
            }
            const double ap = jsMin(BERGE_APRON, edge - foot - 0.6);
            if (ap > 0.5) {
              const double tk = std::floor(st.run / BERGE_TREE_PITCH);
              const double rnd = std::fmod(std::fabs(jsSin(tk * 12.9898 + mx * 0.001) * 43758.5), 1.0);
              if (ap >= BERGE_TREE_MIN_W && tk != std::floor((st.run - l) / BERGE_TREE_PITCH) && rnd < BERGE_TREE_SHARE) {
                const double to = wall + ap * 0.68;
                trees.push_back({mx - uz * side * to, mz + ux * side * to, BERGE_TREE_H[0] + rnd / BERGE_TREE_SHARE * (BERGE_TREE_H[1] - BERGE_TREE_H[0]), rnd * 6.283, false});
              }
            }
          }
          off = wall - 0.25;
        }
        const double cx = mx - uz * side * off, cz = mz + ux * side * off;
        if (inMouth(cx, cz)) continue;
        const double y = std::isnan(capY) ? terrain->heightAt(cx, cz) + 0.15 : capY + 0.03;
        if (!wi) {
          boxAt(out, {cx, cz}, y - 0.3, ux, uz, l / 2 + 0.02, 0.22, 1.2, STONE, FIXED, &STONE_TOP, 0, false, 320);
          boxAt(out, {cx, cz}, y + 0.9, ux, uz, l / 2 + 0.02, 0.27, 0.1, CAP, FIXED, &STONE_TOP, 0, false, 320);
        } else if (!st.hasWall) continue;
        metres += l;
        if (books && std::fmod(std::floor(run / 2), 5.0) != 4) {
          static const Rgb LID{0.1, 0.22, 0.15};
          boxAt(out, {cx - uz * side * 0.05, cz + ux * side * 0.05}, y + 1.0, ux, uz, 0.95, 0.42, 0.62, GREEN);
          boxAt(out, {cx - uz * side * 0.05, cz + ux * side * 0.05}, y + 1.62, ux, uz, 0.98, 0.45, 0.06, LID);
        }
      }
    }
    // the shipped quay walls whose middle is this tile's
    struct Road { std::vector<XZ> p; double r; };
    std::vector<Road> roads;
    for (const PackedEdge* ep : around) if (!ep->foot && !ep->bridge && !ep->tunnel) roads.push_back({unpack(ep->points), ep->width / 2 + ep->walk + QW_TREE_CLEAR});
    auto onRoad = [&](double x, double z) -> bool {
      for (const Road& rd : roads) {
        for (size_t i = 1; i < rd.p.size(); i++) {
          const XZ &a = rd.p[i - 1], &b = rd.p[i];
          const double dx = b.x - a.x, dz = b.z - a.z;
          const double t = jsMax(0, jsMin(1, ((x - a.x) * dx + (z - a.z) * dz) / jsOr1(dx * dx + dz * dz)));
          if (jsHypot({a.x + dx * t - x, a.z + dz * t - z}) < rd.r) return true;
        }
      }
      return false;
    };
    std::vector<QuayWall> near9; std::unique_ptr<WallIndex> own;   // the unmapped ones, with the next tiles' for the joints
    if (steps && !steps->empty()) { const double T = rect.x1 - rect.x0; for (int b = -1; b <= 1; b++) for (int a = -1; a <= 1; a++) { const auto it = steps->find(tileKeyStr(std::floor(rect.x0 / T + .5) + a, std::floor(rect.z0 / T + .5) + b)); if (it != steps->end()) near9.insert(near9.end(), it->second.begin(), it->second.end()); } if (!near9.empty()) own = std::make_unique<WallIndex>(near9); }
    for (const WallIndex* wi : {(const WallIndex*)walls.get(), (const WallIndex*)own.get()}) if (wi) for (size_t wix : wi->inRect(rect)) {
      const QuayWall& w = (*wi->ws)[wix];
      const double len = jsHypot({w.bx - w.ax, w.bz - w.az});
      if (len < 0.2) continue;
      const double ux = (w.bx - w.ax) / len, uz = (w.bz - w.az) / len, nx = uz, nz = -ux;
      {
        const double cx = (w.ax + w.bx) / 2, cz = (w.az + w.bz) / 2;
        const double h1 = terrain->rawHeightAt(cx + nx * QW_STRAY_PROBE, cz + nz * QW_STRAY_PROBE), h2 = terrain->rawHeightAt(cx - nx * QW_STRAY_PROBE, cz - nz * QW_STRAY_PROBE);
        if (std::fabs(h1 - h2) < QW_STRAY_LEVEL && w.top - jsMax(h1, h2) > QW_STRAY_RISE) { quaycut::say(wix, w, 's', w.top, w.top); continue; }
      }
      const auto en = wi->ends(wix);
      const bool cut = quaycut::on() && !w.found; double ta = en[2], tb = en[3];
      const double ea = en[0], eb = en[1], half = (len + ea + eb) / 2;
      const double mx = (w.ax + w.bx) / 2 + ux * (eb - ea) / 2, mz = (w.az + w.bz) / 2 + uz * (eb - ea) / 2;
      const auto bergeTree = [&]() {   // a tree on the lower quay before a plain wall; it stands whatever becomes of the wall itself
        const double rt = hash01(jsRound(mz * 10) + 7, jsRound(mx * 10) + 3); if (rt >= (len / BERGE_TREE_PITCH) * BERGE_TREE_SHARE) return;
        const double tx = mx - nx * QW_TREE_OUT, tz = mz - nz * QW_TREE_OUT; if (wet(tx, tz) || wet(tx - nx * 2, tz - nz * 2) || onRoad(tx, tz)) return;
        if (cut) for (const Water& q : water) if (tx >= q.x0 && tx <= q.x1 && tz >= q.z0 && tz <= q.z1 && terrain->heightAt(tx, tz) < q.level + quaycut::SHORE) return;   // on the bank, down at the water
        trees.push_back({tx, tz, BERGE_TREE_H[0] + rt / BERGE_TREE_SHARE * (len / BERGE_TREE_PITCH) * (BERGE_TREE_H[1] - BERGE_TREE_H[0]), rt * 6.283, false});
      };
      if (cut && !w.parapet && w.top - w.low >= BERGE_MIN_DROP && !inMouth(mx, mz) && !wet(mx - nx * QW_SHELF_PROBE, mz - nz * QW_SHELF_PROBE)) bergeTree();
      if (cut) {   // quay_cut.hpp: no higher than the ground it holds; nothing held, or a second wall beside it: none
        const auto hAt = [&](double x, double z) { return terrain->heightAt(x, z); };
        const bool street = w.parapet && *w.parapet > 0 && !(wet((w.ax + w.bx) / 2 - nx * (QW_DECK_TOE + 1.5), (w.az + w.bz) / 2 - nz * (QW_DECK_TOE + 1.5)) && w.top - w.low < quaycut::LOW_MOST);
        // a lower carriageway or a stair right behind the wall: no strip to fill there (quay_fill.hpp leaves it), the wall stays at that ground
        const auto lowWay = [&](double x, double z) { for (const PackedEdge* e : around) if (!e->tunnel || e->kind == "steps") for (size_t i = 0; i + 3 < e->points.size(); i += 2) { const double ax = e->points[i], az = e->points[i + 1], dx = e->points[i + 2] - ax, dz = e->points[i + 3] - az, t = jsMax(0, jsMin(1, ((x - ax) * dx + (z - az) * dz) / jsMax(1e-6, dx * dx + dz * dz))); if (std::hypot(ax + dx * t - x, az + dz * t - z) > jsMax(e->width, 2.4) / 2 + .3) continue; if (e->kind == "steps" ? (ax + dx / 2 - w.ax) * nx + (az + dz / 2 - w.az) * nz > .9 : i / 2 + 1 < (e->heights ? e->heights->size() : 0) && (*e->heights)[i / 2] + ((*e->heights)[i / 2 + 1] - (*e->heights)[i / 2]) * t < w.top - .5) return true; } return false; };
        bool strip = true; for (double a : {.1, .5, .9}) for (double s : {.6, 1.4, 2.2}) strip = strip && !lowWay(w.ax + (w.bx - w.ax) * a + nx * s, w.az + (w.bz - w.az) * a + nz * s);
        ta = quaycut::topAt(hAt, ta, w.ax + ux * .3, w.az + uz * .3, nx, nz, street, strip); tb = quaycut::topAt(hAt, tb, w.bx - ux * .3, w.bz - uz * .3, nx, nz, street, strip);
        if (jsMax(ta, tb) < w.low + quaycut::HOLDS) { quaycut::say(wix, w, 'h', ta, tb); continue; }
        const double cx = (w.ax + w.bx) / 2, cz = (w.az + w.bz) / 2;
        const auto river = [&](double s) { const double x = cx + nx * s, z = cz + nz * s; for (const Water& q : water) if (x >= q.x0 && x <= q.x1 && z >= q.z0 && z <= q.z1 && q.wet(x, z)) return hAt(x, z) < q.level + quaycut::shore(); return false; };   // the water's outline reaches under many a real quay: only where the ground is under water too
        if (river(1.7) && river(3.2)) { quaycut::say(wix, w, 'r', ta, tb); continue; }   // it stood out in the river
        if (quaycut::twin(hAt, (ta + tb) / 2, *wi->ws, wi->inRect({cx - 20, cz - 20, cx + 20, cz + 20}), wix)) { quaycut::say(wix, w, 't', ta, tb); continue; }
      }
      const double slope = (tb - ta) / len, r = slope * half;
      const double top = (ta + tb) / 2 + slope * (eb - ea) / 2 + (cut ? quaycut::CAP_UP : QW_CAP_UP);
      const double toe = w.parapet ? cut ? (double)quaycut::FACE : (double)QW_DECK_TOE : 0;
      const bool capped = !inMouth(mx, mz);
      const double wtoe = w.parapet ? (double)QW_DECK_TOE : 0; const bool inWater = wet(mx - nx * (wtoe + 1.5), mz - nz * (wtoe + 1.5));
      double level = w.low; if (inWater) for (const Water& q : water) { const double x = mx - nx * (wtoe + 1.5), z = mz - nz * (wtoe + 1.5); if (x >= q.x0 && x <= q.x1 && z >= q.z0 && z <= q.z1 && q.wet(x, z)) { level = q.level; break; } }
      if (cut && w.parapet && inWater && !wet(mx - nx * (toe + .03), mz - nz * (toe + .03))) boxAt(out, {mx - nx * (toe + wtoe) / 2, mz - nz * (toe + wtoe) / 2}, w.low - 0.3, ux, uz, half, (wtoe - toe) / 2 + .02, jsMax(.1, level + quaycut::FOOTING - w.low + .3), BERGE_WALL, ASHLAR, &STONE_TOP, 0, true, 260, w.low);
      boxAt(out, {mx + nx * (QW_THICK - toe) / 2, mz + nz * (QW_THICK - toe) / 2}, w.low - (w.found ? STEP_SINK : 0.3), ux, uz, half, (QW_THICK + toe) / 2, top - w.low + (w.found ? STEP_SINK : 0.3) - (capped ? QW_CAP_SINK : 0), w.found == 3 ? STEP_CONCRETE : w.found == 2 ? STEP_RENDER : BERGE_WALL, w.found > 1 ? FIXED : ASHLAR, &STONE_TOP, r, false, w.found > 1 ? 0 : inWater ? 260 : 200, w.low);
      if (top - w.low > 1.5 && w.found < 2) boxAt(out, {mx - nx * (toe + QW_CORDON_OUT / 2), mz - nz * (toe + QW_CORDON_OUT / 2)}, top - QW_CORDON_H - 0.25, ux, uz, half, QW_CORDON_OUT / 2 + 0.02, QW_CORDON_H, CORDON, ASHLAR, &STONE_TOP, r, true, 320);
      if (inWater && !WALL_SAYS) boxAt(out, {mx - nx * (toe + 0.03), mz - nz * (toe + 0.03)}, w.low - 0.3, ux, uz, half, 0.03, QW_STAIN_H + 0.3, STAIN);
      if (!capped) { quaycut::say(wix, w, 'm', ta, tb); continue; }
      static const Rgb paving{quaycut::PAVING[0], quaycut::PAVING[1], quaycut::PAVING[2]};
      if (cut) {   // the stone under the ground; the ground itself comes up to the parapet (quay_fill.hpp); at the face a kerb (the water's edge of a lower quay), or the street's parapet
        boxAt(out, {mx + nx * (QW_THICK - toe) / 2, mz + nz * (QW_THICK - toe) / 2}, top - quaycut::CAP_UP - quaycut::UNDER - QW_CAP_T, ux, uz, half, (QW_THICK + toe) / 2, QW_CAP_T, paving, FIXED, &paving, r, true);
        const double up = top - level;
        const bool lower = inWater && (up < quaycut::LOW_ALWAYS || (up < quaycut::LOW_MOST && quaycut::lowerQuay([&](double x, double z) { return terrain->heightAt(x, z); }, mx, mz, ux, uz, top)));
        quaycut::say(wix, w, lower ? 'K' : (w.parapet ? *w.parapet > 0 : top - w.low >= QW_PARAPET_DROP) ? 'P' : 'O', ta, tb);
        if (lower) boxAt(out, {mx - nx * (toe - quaycut::KERB_W / 2), mz - nz * (toe - quaycut::KERB_W / 2)}, top - 0.35, ux, uz, half, quaycut::KERB_W / 2, quaycut::KERB_H + 0.35 - quaycut::CAP_UP, CAP, FIXED, &STONE_TOP, r, true, 320);
        else if (w.parapet ? *w.parapet > 0 : top - w.low >= QW_PARAPET_DROP) {
          const double in = w.parapet ? 0.24 - toe : QW_PARAPET_IN, tall = w.parapet ? jsMin(*w.parapet, quaycut::PARAPET) : (double)quaycut::PARAPET; const XZ pc{mx + nx * in, mz + nz * in};
          boxAt(out, pc, top - 0.35, ux, uz, half, 0.22, tall + .3, STONE, FIXED, &STONE_TOP, r, true, 320);
          boxAt(out, pc, top + tall - 0.1, ux, uz, half, quaycut::COPING_HW, QW_COPING_H, CAP, FIXED, &STONE_TOP, r, true, 320);
        }
        if (w.parapet) continue;
      }
      const double c = QW_CAP_WIDE ? jsMax(w.cap, QW_THICK) : QW_THICK;
      if (!cut) boxAt(out, {mx + nx * c / 2, mz + nz * c / 2}, top - QW_CAP_T, ux, uz, half, c / 2 + QW_CAP_PROUD, QW_CAP_T, w.found == 3 ? STEP_CONCRETE : PAVE, FIXED, w.found == 3 ? &STEP_CONCRETE : &PAVE, r, true);
      if (w.found) continue;   // no stairs, trees or parapet
      const bool shelf = !wet(mx - nx * QW_SHELF_PROBE, mz - nz * QW_SHELF_PROBE);
      if (w.parapet) {
        if (*w.parapet > 0) {
          const XZ pc{mx + nx * QW_PARAPET_IN, mz + nz * QW_PARAPET_IN};
          boxAt(out, pc, top - 0.05, ux, uz, half, 0.22, *w.parapet, STONE, FIXED, &STONE_TOP, r, true, 320);
          boxAt(out, pc, top + *w.parapet - 0.1, ux, uz, half, QW_COPING_HW, QW_COPING_H, CAP, FIXED, &STONE_TOP, r, true, 320);
        }
        continue;
      }
      if (shelf && (cut ? top - quaycut::CAP_UP : w.top) - w.low >= BERGE_MIN_DROP) {
        const double rnd = hash01(jsRound(mx * 10), jsRound(mz * 10));
        bool foot = true; if (cut) for (double al : {-len / 2, 0., len / 2, len / 2 + 2}) for (double o : {.4, BERGE_STAIR_W, 3.}) if (terrain->heightAt(mx + ux * al - nx * o, mz + uz * al - nz * o) > w.low + .5) foot = false;   // an invented flight stands on the lower quay, never half buried in a pavement (white steps on Quai d'Orsay)
        if (foot && rnd < len / BERGE_STAIR_PITCH) {
          quaycut::say(wix, w, 'S', ta, tb);
          const double n = std::ceil(((cut ? top - quaycut::CAP_UP : w.top) - w.low) / BERGE_STAIR_RISE);
          for (double k = 0; k < n; k++) {
            const double along = (k + 0.5) * BERGE_STAIR_TREAD - len / 2;
            const XZ sp{mx + ux * along - nx * (BERGE_STAIR_W / 2), mz + uz * along - nz * (BERGE_STAIR_W / 2)};
            boxAt(out, sp, w.low - 0.1, ux, uz, BERGE_STAIR_TREAD / 2, BERGE_STAIR_W / 2, (k + 1) * (top - w.low) / n + 0.1, BERGE_WALL, ASHLAR, &STONE_TOP, 0, false, 320);
          }
        }
        if (!cut) bergeTree();
      }
      if (!cut && w.top - w.low >= QW_PARAPET_DROP) {
        const XZ pc{mx + nx * QW_PARAPET_IN, mz + nz * QW_PARAPET_IN};
        boxAt(out, pc, top - 0.05, ux, uz, half, 0.22, 1.05, STONE, FIXED, &STONE_TOP, r, true, 320);
        boxAt(out, pc, top + 0.95, ux, uz, half, QW_COPING_HW, QW_COPING_H, CAP, FIXED, &STONE_TOP, r, true, 320);
      }
    }
    if (PLAGES) for (const PackedEdge& e : edges) {
      if (!e.name || e.name->empty() || !plagesName(*e.name) || e.bridge || e.tunnel) continue;
      const std::vector<XZ> pts = unpack(e.points);
      double run = 0;
      for (size_t i = 1; i < pts.size(); i++) {
        const XZ &a = pts[i - 1], &b = pts[i];
        const double seg = jsHypot({b.x - a.x, b.z - a.z});
        if (seg < 0.1) continue;
        const double ux = (b.x - a.x) / seg, uz = (b.z - a.z) / seg;
        for (double s = 0; s < seg - 1e-6; s += 2) {
          const double l = jsMin(2, seg - s);
          const double mx = a.x + ux * (s + l / 2), mz = a.z + uz * (s + l / 2);
          run += l;
          if (mx < PLAGES_X0 || mx > PLAGES_X1 || !mine(mx, mz)) continue;
          if (inMouth(mx, mz)) continue;
          double side = 0, edge = INFINITY;
          for (double sd : {-1.0, 1.0}) for (double o = e.width / 2; o <= 15; o += 0.5) {
            if (wet(mx - uz * sd * o, mz + ux * sd * o)) { if (o < edge) { edge = o; side = sd; } break; }
          }
          if (side == 0) continue;
          const double o0 = e.width / 2 + 0.2, o1 = jsMin(edge - 0.4, o0 + PLAGES_W);
          if (o1 - o0 < 1) continue;
          const double om = (o0 + o1) / 2;
          auto at = [&](double o) { return XZ{mx - uz * side * o, mz + ux * side * o}; };
          const double y = terrain->heightAt(at(om).x, at(om).z);
          boxAt(out, at(om), y - 0.1, ux, uz, l / 2 + 0.02, (o1 - o0) / 2, 0.16, SAND);
          if (std::floor(run / PARASOL_PITCH) != std::floor((run - l) / PARASOL_PITCH)) {
            const double k = std::floor(run / PARASOL_PITCH);
            const XZ c = at(om);
            static const Rgb POLE{0.85, 0.85, 0.82};
            boxAt(out, c, y, ux, uz, 0.03, 0.03, 2.3, POLE);
            const Rgb& col = PARASOLS[(size_t)std::fmod(k, 4.0)];
            boxAt(out, c, y + 2.2, ux, uz, 1.1, 1.1, 0.1, col);
            boxAt(out, c, y + 2.3, ux, uz, 0.6, 0.6, 0.1, col);
            for (double dd : {-0.7, 0.7}) {
              const XZ q{c.x + ux * dd, c.z + uz * dd};
              static const Rgb BLUE{0.2, 0.4, 0.75}, WHITE{0.95, 0.95, 0.92};
              boxAt(out, q, y + 0.06, -uz * side, ux * side, 0.8, 0.28, 0.22, std::fmod(k, 2.0) != 0 ? BLUE : WHITE);
            }
          }
        }
      }
    }
    // the river outline's own wall
    if (drop > 0) {
      static const Rgb wallStone{0.6, 0.57, 0.51};
      for (const Water& w : water) {
        if (w.x1 < rect.x0 || w.x0 > rect.x1 || w.z1 < rect.z0 || w.z0 > rect.z1) continue;
        const double level = w.level;
        std::vector<const std::vector<XZ>*> rings{&w.ring};
        for (const auto& h : w.holes) rings.push_back(&h);
        for (const auto* ringp : rings) {
          const std::vector<XZ>& ring = *ringp;
          for (size_t i = 0; i < ring.size(); i++) {
            const XZ& a = ring[i]; const XZ& b = ring[(i + 1) % ring.size()];
            const double len = jsHypot({b.x - a.x, b.z - a.z});
            const double n = jsMax(1, std::ceil(len / 3));
            for (double k = 0; k < n; k++) {
              const XZ p0{a.x + ((b.x - a.x) * k) / n, a.z + ((b.z - a.z) * k) / n};
              const XZ p1{a.x + ((b.x - a.x) * (k + 1)) / n, a.z + ((b.z - a.z) * (k + 1)) / n};
              if (!mine((p0.x + p1.x) / 2, (p0.z + p1.z) / 2)) continue;
              {
                const double mx = (p0.x + p1.x) / 2, mz = (p0.z + p1.z) / 2;
                const double nx = (p1.z - p0.z) / (len / n), nz = -(p1.x - p0.x) / (len / n);
                if (wet(mx + nx * 1.5, mz + nz * 1.5) && wet(mx - nx * 1.5, mz - nz * 1.5)) {
                  double lv = level;
                  for (const Water& q : water) if (&q != &w && q.x0 <= mx && mx <= q.x1 && q.z0 <= mz && mz <= q.z1) lv = jsMin(lv, q.level);
                  const double y = lv + 0.03;
                  seam.quad({V3{p0.x - nx * 2.5, y, p0.z - nz * 2.5}, V3{p1.x - nx * 2.5, y, p1.z - nz * 2.5}, V3{p1.x + nx * 2.5, y, p1.z + nz * 2.5}, V3{p0.x + nx * 2.5, y, p0.z + nz * 2.5}},
                            {0, 1, 0}, {V2{0, 0}, V2{1, 0}, V2{1, 1}, V2{0, 1}}, {0, 0, 0}, 0);
                  continue;
                }
              }
              if (wi && !wi->inRect({(p0.x + p1.x) / 2 - QW_RING_SKIP, (p0.z + p1.z) / 2 - QW_RING_SKIP, (p0.x + p1.x) / 2 + QW_RING_SKIP, (p0.z + p1.z) / 2 + QW_RING_SKIP}).empty()) continue;
              const double nx = (p1.z - p0.z) / (len / n), nz = -(p1.x - p0.x) / (len / n);
              auto bankTop = [&](const XZ& q) -> double {
                double h = terrain->heightAt(q.x, q.z);
                for (double sd : {-1.0, 1.0}) for (double o = 0.5; o <= WALL_TOP_REACH; o += 0.5) {
                  const double x = q.x + nx * sd * o, z = q.z + nz * sd * o;
                  if (!wet(x, z)) h = jsMax(h, terrain->heightAt(x, z));
                }
                return h;
              };
              const double t0 = bankTop(p0), t1 = bankTop(p1);
              if (jsMax(t0, t1) - level < 0.3) continue;
              out.quad({V3{p0.x, level - 0.4, p0.z}, V3{p1.x, level - 0.4, p1.z}, V3{p1.x, t1 + 0.1, p1.z}, V3{p0.x, t0 + 0.1, p0.z}},
                       {(p1.z - p0.z) / (len / n), 0, -(p1.x - p0.x) / (len / n)}, {V2{0, 0}, V2{1, 0}, V2{1, 1}, V2{0, 1}}, wallStone, FIXED);
            }
          }
        }
      }
    }
    (void)metres;
    const bool hasSeam = !seam.indices.empty();
    const bool hasOut = !out.indices.empty();
    if (hasSeam && !hasOut) { res.push_back({name + ":seam", 1, "water", std::move(seam)}); return res; }
    if (!hasOut) return res;
    // quays.ts:712 the mesh in the base group (wallsFirst), its seam as a child, then the depth-only copies in groups 1-3
    TileMesh m{name, 0, "cartoonQuay", out};
    res.push_back(m);
    if (hasSeam) res.push_back({name + ":seam", 1, "water", std::move(seam)});
    for (int g = 1; g <= 3; g++) res.push_back({"ground:occluder:" + name + ":" + std::to_string(g), g, "occluder", out});
    return res;
  }
};

}  // namespace quays
}  // namespace geo
