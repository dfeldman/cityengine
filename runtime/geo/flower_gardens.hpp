// flower_gardens.hpp — src/render/flower-gardens.ts (complete bar gardenBuilder, which is a landmark's lat/lon wrapper): dahlias, tulips and irises on the
// rose-bed grid, flowerBed / flowerBorder, layoutGarden, and the gardens (flower-gardens.json) whose baked beds garden.ts plants. Line-by-line, tagged
// `// flower-gardens.ts:N`. Golden: golden/roses.ts; test: tests/roses_test.cpp.
#pragma once
#include "roses.hpp"
#include "places/flower_gardens.hpp"
#include "projection.hpp"

namespace geo {
namespace rose {

enum class Flower { Rose, Dahlia, Tulip, Iris };

struct FlowerCfg {  // flower-gardens.ts:21 FLOWER
  double DAHLIA_STEP = 0.9, DAHLIA_H[2] = {0.95, 1.45}, DAHLIA_R = 0.42, TULIP_STEP = 0.5, TULIP_H = 0.42, TULIP_BAND = 2.4;
  double IRIS_STEP = 0.62, IRIS_H[2] = {0.6, 0.9}, IRIS_R = 0.3, BED_MAX = 1400, BED = 1.8, WALK = 1.4, MARGIN = 1.5, CROSS = 14, CROSS_W = 2;
};
inline const FlowerCfg FLOWER{};

inline const std::vector<Rgb> DAHLIAS = {{0.45, 0.02, 0.05}, {0.55, 0.05, 0.25}, {0.72, 0.28, 0.04}, {0.72, 0.56, 0.08}, {0.74, 0.71, 0.62},  // :46
  {0.66, 0.3, 0.42}, {0.3, 0.06, 0.32}, {0.7, 0.2, 0.14}, {0.6, 0.1, 0.4}, {0.74, 0.5, 0.3}};
inline const std::vector<Rgb> TULIPS = {{0.6, 0.02, 0.03}, {0.74, 0.6, 0.04}, {0.68, 0.22, 0.36}, {0.76, 0.74, 0.66}, {0.74, 0.3, 0.03},  // :48
  {0.3, 0.07, 0.38}, {0.24, 0.01, 0.05}, {0.72, 0.42, 0.5}};
inline const std::vector<Rgb> IRISES = {{0.2, 0.1, 0.48}, {0.12, 0.13, 0.5}, {0.46, 0.38, 0.62}, {0.68, 0.6, 0.12}, {0.72, 0.7, 0.66},  // :50
  {0.42, 0.2, 0.08}, {0.32, 0.08, 0.3}};
inline const Rgb IRIS_LEAF{0.07, 0.12, 0.07};  // :52
inline Rgb pick(const std::vector<Rgb>& list, double a, double b) {  // :55
  const double n = (double)list.size();
  return list[(size_t)std::fmod(std::floor(roseNoise(a, b) * n), n)];
}

// :59 a staked dahlia
inline void dahlia(MeshBuilder& out, double x, double y, double z, double h, const Rgb& bloom, double seed) {
  const double R = FLOWER.DAHLIA_R;
  lump(out, x, y, z, {{0, R * 0.4}, {h * 0.45, R * 0.95}, {h * 0.78, R}, {h, R * 0.55}}, {{ROSE_LEAF, FOLIAGE}, {ROSE_LEAF, FOLIAGE}, {bloom, BLOSSOM}}, 6, seed * 0.7, seed);
}
// :66 a cell of massed tulips
inline void tulips(MeshBuilder& out, double x, double y, double z, double h, const Rgb& bloom, double seed) {
  const double r = FLOWER.TULIP_STEP * 0.62;
  lump(out, x, y, z, {{0, r * 0.8}, {h * 0.55, r * 0.9}, {h, r * 0.85}}, {{ROSE_LEAF, FOLIAGE}, {bloom, BLOSSOM}}, 4, seed * 0.3 + JS_PI / 4, seed);
}
// :72 a clump of bearded iris
inline void iris(MeshBuilder& out, double x, double y, double z, double h, const Rgb& bloom, double seed) {
  const double R = FLOWER.IRIS_R;
  lump(out, x, y, z, {{0, R * 0.55}, {h * 0.68, R}, {h, R * 0.7}}, {{IRIS_LEAF, FOLIAGE}, {bloom, BLOSSOM}}, 5, seed, seed);
}

// :78 one plant of `flower` at a point; `bed` is the bed's seed, `u` how far along the bed
inline void plant(MeshBuilder& out, Flower flower, double x, double y, double z, double bed, double u) {
  const double s = std::floor(x * 7 + z * 13);
  if (flower == Flower::Dahlia) {
    const double a = FLOWER.DAHLIA_H[0], b = FLOWER.DAHLIA_H[1];
    dahlia(out, x, y, z, a + roseNoise(z, x) * (b - a), pick(DAHLIAS, jsRound(x * 0.7), jsRound(z * 0.7) + bed), s);
  } else if (flower == Flower::Tulip) {
    tulips(out, x, y, z, FLOWER.TULIP_H * (0.9 + roseNoise(x, z) * 0.2), toned(pick(TULIPS, bed, std::floor(u / FLOWER.TULIP_BAND)), 0.92 + roseNoise(z, x) * 0.16), s);
  } else {
    const double a = FLOWER.IRIS_H[0], b = FLOWER.IRIS_H[1];
    iris(out, x, y, z, a + roseNoise(z, x) * (b - a), pick(IRISES, bed, roseNoise(x, z) < 0.8 ? 0 : 1), s);
  }
}
inline double stepOf(Flower f) { return f == Flower::Dahlia ? FLOWER.DAHLIA_STEP : f == Flower::Tulip ? FLOWER.TULIP_STEP : FLOWER.IRIS_STEP; }  // :91

// :94 a bed of `flower`, its part inside x0..x1, z0..z1
inline void flowerBed(MeshBuilder& out, Flower flower, const std::vector<Point>& ring, const RoseBedShape& shape, double seed, double x0, double z0, double x1, double z1, const HeightFn& y = ZERO_Y) {
  if (flower == Flower::Rose) return roseBed(out, ring, shape, seed, x0, z0, x1, z1, y);
  const double step = jsMax(stepOf(flower), std::sqrt(shape.area / FLOWER.BED_MAX));
  const Point a = shape.spine[0], b = shape.spine[1];
  const double L = jsOr1(jsHypot({b.x - a.x, b.z - a.z}));
  const double ux = (b.x - a.x) / L, uz = (b.z - a.z) / L;
  for (double zi = std::ceil(z0 / step); zi * step < z1; zi++) {
    const double z = zi * step;
    const double odd = (double)(toInt32(zi) & 1);
    for (double x = (std::ceil(x0 / step - odd * 0.5) + odd * 0.5) * step; x < x1; x += step) {
      const double px = x + (roseNoise(x, z + 3) - 0.5) * step * 0.25, pz = z + (roseNoise(x + 3, z) - 0.5) * step * 0.25;
      if (!rose::insideRing(ring, px, pz)) continue;
      plant(out, flower, px, y(px, pz), pz, seed, (px - a.x) * ux + (pz - a.z) * uz);
    }
  }
}

// :111 a row of `flower` just inside a lawn's edge, its part in x0..x1, z0..z1
inline void flowerBorder(MeshBuilder& out, Flower flower, const std::vector<Point>& ring, double seed, double x0, double z0, double x1, double z1, const HeightFn& y = ZERO_Y) {
  if (flower == Flower::Rose) return roseBorder(out, ring, seed, x0, z0, x1, z1, y);
  const size_t N = ring.size();
  const double step = stepOf(flower);
  double cx = 0, cz = 0;
  for (const Point& p : ring) { cx += p.x; cz += p.z; }
  cx /= (double)N; cz /= (double)N;
  std::vector<Point> inner;
  for (const Point& p : ring) { const double d = jsOr1(jsHypot({p.x - cx, p.z - cz})), k = jsMax(0, d - 0.6) / d; inner.push_back({cx + (p.x - cx) * k, cz + (p.z - cz) * k}); }
  double run = 0;
  for (size_t i = 0; i < N; i++) {
    const Point p = inner[i], q = inner[(i + 1) % N];
    const double L = jsHypot({q.x - p.x, q.z - p.z}), n = std::floor(L / step);
    for (double k = 0; k < n; k++) {
      const double t = (k + 0.5) / n, px = p.x + (q.x - p.x) * t, pz = p.z + (q.z - p.z) * t;
      run += step;
      if (px < x0 || px >= x1 || pz < z0 || pz >= z1 || !rose::insideRing(ring, px, pz)) continue;
      plant(out, flower, px, y(px, pz), pz, seed, run);
    }
  }
}

// :132 a bed's whole extent
inline std::array<double, 4> boxOf(const std::vector<Point>& r) {
  std::array<double, 4> b = {INFINITY, INFINITY, -INFINITY, -INFINITY};
  for (const Point& p : r) b = {jsMin(b[0], p.x), jsMin(b[1], p.z), jsMax(b[2], p.x), jsMax(b[3], p.z)};
  return b;
}

enum class GroundKind { Lawn, Gravel };
struct GardenLayout {  // :135; NAN = absent
  Flower flower = Flower::Rose;
  double bed = NAN, walk = NAN, margin = NAN, cross = NAN, crossW = NAN;
  GroundKind ground = GroundKind::Lawn;
  bool across = false;
  double turn = 0, seed = 1;
};
inline const Rgb GROUND_LAWN{0.12, 0.2, 0.075}, GROUND_GRAVEL{0.72, 0.67, 0.55}, GROUND_SOIL{0.2, 0.15, 0.1};  // :151

// :158 a show garden inside `ring`: its ground, then strips of bed with walks between, cut by cross walks, every bed planted
inline void layoutGarden(MeshBuilder& out, const std::vector<Point>& ring, const GardenLayout& o) {
  const double bed = std::isnan(o.bed) ? FLOWER.BED : o.bed, walk = std::isnan(o.walk) ? FLOWER.WALK : o.walk, margin = std::isnan(o.margin) ? FLOWER.MARGIN : o.margin;
  const double cross = std::isnan(o.cross) ? FLOWER.CROSS : o.cross, crossW = std::isnan(o.crossW) ? FLOWER.CROSS_W : o.crossW, seed = o.seed;
  capPolygonWithHoles(out, {ring}, 0.03, o.ground == GroundKind::Gravel ? GROUND_GRAVEL : GROUND_LAWN, 0, 30, 4);
  const RoseBedShape sh = roseBedShape(ring);
  const double t = jsAtan2(sh.spine[1].z - sh.spine[0].z, sh.spine[1].x - sh.spine[0].x) + (o.across ? JS_PI / 2 : 0) + (o.turn * JS_PI) / 180;
  const double c = jsCos(t), s = jsSin(t);
  auto toF = [&](const Point& p) -> Point { return {p.x * c + p.z * s, -p.x * s + p.z * c}; };
  auto sw = [&](double a, double b) -> Point { return {a * c - b * s, a * s + b * c}; };
  std::vector<Point> fr; for (const Point& p : ring) fr.push_back(toF(p));
  const auto bx = boxOf(fr);
  const double a0 = bx[0], b0 = bx[1], a1 = bx[2], b1 = bx[3];
  auto ok = [&](const Point& p) -> bool {
    if (!rose::insideRing(ring, p.x, p.z)) return false;
    const double d[4][2] = {{1, 0}, {-1, 0}, {0, 1}, {0, -1}};
    for (const auto& q : d) if (!rose::insideRing(ring, p.x + q[0] * margin, p.z + q[1] * margin)) return false;
    return true;
  };
  double k = 0;
  for (double b = b0 + margin + (std::fmod(b1 - b0 - 2 * margin, bed + walk) + walk) / 2; b + bed <= b1 - margin; b += bed + walk) {
    const double segs = jsMax(1, jsRound((a1 - a0) / cross));
    for (double g = 0; g < segs; g++) {
      const double sa = a0 + ((a1 - a0) * g) / segs + (g > 0 ? crossW / 2 : 0), ea = a0 + ((a1 - a0) * (g + 1)) / segs - (g < segs - 1 ? crossW / 2 : 0);
      double p = sa, q = ea;
      while (p < q && !(ok(sw(p, b)) && ok(sw(p, b + bed)))) p += 0.4;
      while (q > p && !(ok(sw(q, b)) && ok(sw(q, b + bed)))) q -= 0.4;
      if (q - p < jsMin(2, bed)) continue;
      const std::vector<Point> r = {sw(p, b), sw(q, b), sw(q, b + bed), sw(p, b + bed)};
      capPolygonWithHoles(out, {r}, 0.07, GROUND_SOIL, 0, 30, 4);
      const auto bb = boxOf(r);
      flowerBed(out, o.flower, r, roseBedShape(r), seed * 100 + k++, bb[0], bb[1], bb[2] + 0.01, bb[3] + 0.01, [](double, double) { return 0.07; });
    }
  }
}

// :189 a builder for a landmark entry at (lat, lon) with `front: 180` (local x east, z north): layoutGarden in the lat/lon outline
inline std::function<void(MeshBuilder&)> gardenBuilder(double lat, double lon, const std::vector<std::array<double, 2>>& ringLL, const GardenLayout& o) {
  const double k = 111320 * jsCos((lat * JS_PI) / 180);
  std::vector<Point> ring;
  for (const auto& ll : ringLL) ring.push_back({(ll[1] - lon) * k, (ll[0] - lat) * 111320});
  return [ring, o](MeshBuilder& out) { layoutGarden(out, ring, o); };
}

// :200 the gardens whose BAKED beds take a flower at runtime (garden.ts): flower-gardens.json
inline Flower flowerNamed(const std::string& n) { return n == "dahlia" ? Flower::Dahlia : n == "tulip" ? Flower::Tulip : n == "iris" ? Flower::Iris : Flower::Rose; }

// garden.ts:447 roseRings: FLOWER_GARDENS' rings placed in the city's local frame (empty without a projection)
struct FlowerRing { Flower flower; bool edgeLawns; std::vector<Point> ring; };
inline std::vector<FlowerRing> flowerRings(const Projection* proj, const places::FlowerGardens* list) {
  std::vector<FlowerRing> out;
  if (!proj || !list) return out;
  for (const auto& r : list->gardens) {
    FlowerRing fr{flowerNamed(r.flower), r.edgeLawns, {}};
    for (const auto& ll : r.ring) { const geo::Point p = proj->toLocal(ll); fr.ring.push_back({p.x, p.z}); }
    out.push_back(std::move(fr));
  }
  return out;
}
// garden.ts:486 the gardens' own extra lawns, placed
inline std::vector<std::vector<Point>> flowerLawns(const Projection* proj, const places::FlowerGardens* list) {
  std::vector<std::vector<Point>> out;
  if (!proj || !list) return out;
  for (const auto& r : list->gardens)
    for (const auto& l : r.lawns) {
      std::vector<Point> ring;
      for (const auto& ll : l) { const geo::Point p = proj->toLocal(ll); ring.push_back({p.x, p.z}); }
      out.push_back(std::move(ring));
    }
  return out;
}
// garden.ts:495-502 what a flat is to the rosarium it lies in: the flower (or none) and the bed's shape (a lawn in an edgeLawns garden is a border, whatever its size)
struct FlatRose { bool has = false; Flower flower = Flower::Rose; RoseBedShape shape{}; };
inline FlatRose flatRose(const std::vector<FlowerRing>& rings, const std::string& kind, const std::vector<Point>& ring, double x0, double z0, double x1, double z1) {
  FlatRose o;
  if (kind != "bed" && kind != "lawn") return o;
  const double cx = (x0 + x1) / 2, cz = (z0 + z1) / 2;
  for (const FlowerRing& r : rings) {
    if (rose::insideRing(r.ring, cx, cz) && (kind == "bed" || r.edgeLawns)) {
      o.has = true; o.flower = r.flower; o.shape = roseBedShape(ring);
      if (kind == "lawn") o.shape.role = Role::Border;
      break;
    }
  }
  return o;
}

}  // namespace rose
}  // namespace geo
