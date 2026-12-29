// terraces.hpp — src/render/terraces.ts (buildTerraces: the café terraces, a table, chairs, pots, a board, a planter row in front of every food POI) and the seat list
// cafe-diners.ts consumes (`Seat`). Line-by-line port, `// terraces.ts:N` tags, TS names kept.
// The TS layer's Babylon tail (new Mesh, cartoonMaterial 'cartoonTerrace' non-stone, renderingGroupId 3) and `groundSampler` (the highest DRAWN ground triangle near the kerb,
// found by picking the scene's meshes) are the caller's: `ground(x, z)` is a template parameter (the golden and the C++ test pass terrain.heightAt + 0.15, which is what the TS
// returns when no ground mesh answers). `seats` is optional as in the TS: with none there are no dishes on the tables.
#pragma once
#include "fences.hpp"
#include "furniture_marks.hpp"
#include "tune.hpp"
#include <algorithm>
#include <cmath>
#include <cstdint>
#include <optional>
#include <string>
#include <unordered_map>
#include <vector>
#include "frontage.hpp"
#include "js_atrig.hpp"
#include "js_trig.hpp"
#include "jsnum.hpp"
#include "mesh_builder.hpp"
#include "models.hpp"
#include "boulevard_furniture.hpp"
#include "tile.hpp"

namespace geo {
namespace terraces {

using Rgb3 = Rgb;  // landmarks/models.hpp Rgb = V3

/** cafe-diners.ts:30 a taken chair: where its seat is (the chair's foot point), and the way the chair faces */
struct Seat { double x = 0, y = 0, z = 0, yaw = 0, tx = 0, ty = 0, tz = 0; };      // people: and the foot of its table

// terraces.ts:26 mostly pale marble tops; the weave mostly natural rattan, some in a café's colour
inline const Rgb3 TOP[3] = {{0.82, 0.81, 0.77}, {0.82, 0.81, 0.77}, {0.2, 0.2, 0.22}};
inline const Rgb3 WEAVE[13] = {{0.5, 0.36, 0.2}, {0.44, 0.3, 0.17}, {0.16, 0.24, 0.36}, {0.4, 0.12, 0.1}, {0.16, 0.28, 0.2},
  {0.82, 0.78, 0.68}, {0.12, 0.12, 0.13}, {0.62, 0.16, 0.14}, {0.2, 0.36, 0.52}, {0.78, 0.62, 0.22}, {0.3, 0.45, 0.3},
  {0.55, 0.2, 0.35}, {0.9, 0.88, 0.84}};
/** terraces.ts:41 the share of tables with somebody at them */
TUNE(double, IRON_SHARE, 0.45); TUNE(double, WING_SHARE, 0.45); TUNE(double, WING_LEAST, 4.0);   // (port) terraces with glass wings at their ends, and the shortest that has them
TUNE(double, OCCUPANCY, 0.5);
/** :61 the chair seat's centre height; :63 the share of a taken table's chairs that are sat in */
TUNE(double, SEAT_Y, 0.49);
TUNE(double, CHAIR_TAKEN, 0.85);
inline const Rgb3 CHINA = {0.94, 0.94, 0.92};
inline const Rgb3 WINE = {0.42, 0.06, 0.1};
inline const Rgb3 BEER = {0.86, 0.62, 0.18};
inline const Rgb3 COFFEE = {0.3, 0.18, 0.1};
inline const Rgb3 FOOD[4] = {{0.72, 0.5, 0.22}, {0.36, 0.55, 0.22}, {0.62, 0.28, 0.18}, {0.85, 0.72, 0.4}};

/** :71 What is on the table in front of a diner, at the origin on a table top 0.735 m up: a cup, a glass or a plate. */
inline void dish(MeshBuilder& out, double h) {
  if (fine::mark(out, fine::DISH + (h < .35 ? 0 : h < .5 ? 1 : h < .6 ? 2 : std::fmod(h * 97, 1.0) < .5 ? 3 : 4))) return;   // (port) furniture_fine.hpp
  const double y = 0.735;
  if (h < 0.35) {
    prism(out, 0, 0, y, y + 0.008, 0.07, 10, CHINA);
    prism(out, 0, 0, y + 0.008, y + 0.07, 0.04, 8, CHINA);
    prism(out, 0, 0, y + 0.07, y + 0.072, 0.034, 8, COFFEE);
  } else if (h < 0.6) {
    const bool beer = h > 0.5;
    prism(out, 0, 0, y, y + 0.01, 0.03, 6, CHINA);
    prism(out, 0, 0, y + 0.01, y + (beer ? 0.02 : 0.08), 0.006, 4, CHINA);
    prism(out, 0, 0, y + (beer ? 0.02 : 0.08), y + (beer ? 0.15 : 0.13), beer ? 0.035 : 0.03, 8, beer ? BEER : WINE);
  } else {
    prism(out, 0, 0, y, y + 0.012, 0.12, 12, CHINA);
    prism(out, 0.01, -0.01, y + 0.012, y + 0.04, 0.07, 7, FOOD[(long)std::floor(h * 97) % 4]);
    prism(out, 0.13, 0.06, y, y + 0.1, 0.028, 8, h > 0.8 ? WINE : CHINA);
  }
}

/** :95 A bistro table: a round top on a single column and a cast foot. At the origin, 0.74 m high. */
inline void table(MeshBuilder& out, const Rgb3& top) {
  if (fine::mark(out, fine::BISTRO_TABLE, 0, 0, 0, 0, top)) return;   // (port) furniture_fine.hpp
  const Rgb3 iron = {0.12, 0.12, 0.13};
  prism(out, 0, 0, 0, 0.04, 0.24, 6, iron);
  prism(out, 0, 0, 0.04, 0.71, 0.03, 4, iron);
  prism(out, 0, 0, 0.71, 0.735, 0.3, 14, top);
}

/** :108 A woven bistro chair facing +z: four thin legs, a thin seat, a lower back on two uprights. */
inline void chair(MeshBuilder& out, const Rgb3& weave, const Rgb3& pattern) {
  if (fine::mark(out, fine::BISTRO_CHAIR, 0, 0, 0, 0, weave, pattern)) return;   // (port)
  const Rgb3 frame = {weave[0] * 0.5, weave[1] * 0.5, weave[2] * 0.5};
  const double sy = SEAT_Y;
  const double legs[4][2] = {{-0.17, -0.17}, {0.17, -0.17}, {-0.17, 0.17}, {0.17, 0.17}};
  for (const auto& l : legs) box(out, l[0], (sy - 0.02) / 2, l[1], 0.016, (sy - 0.02) / 2, 0.016, frame, FIXED);
  box(out, 0, sy, 0, 0.2, 0.02, 0.2, weave, FIXED);
  box(out, 0, sy + 0.022, 0, 0.2, 0.004, 0.05, pattern, FIXED);
  for (double lx : {-0.17, 0.17}) box(out, lx, sy + 0.205, -0.18, 0.016, 0.2, 0.016, frame, FIXED);
  box(out, 0, sy + 0.295, -0.19, 0.19, 0.08, 0.012, weave, FIXED);
  box(out, 0, sy + 0.185, -0.19, 0.19, 0.03, 0.014, pattern, FIXED);
}

/** :131 A copy of `part` turned by `h` and moved to (x, y, z). */
inline void stamp(MeshBuilder& out, const MeshBuilder& part, double x, double y, double z, double h) {
  fine::along(part, out, x, y, z, h);   // (port)
  const double c = jsCos(h);
  const double s = jsSin(h);
  const uint32_t base = (uint32_t)(out.positions.size() / 3);
  for (size_t i = 0; i < part.positions.size(); i += 3) {
    const double px = part.positions[i];
    const double pz = part.positions[i + 2];
    out.positions.push_back(x + px * c + pz * s);
    out.positions.push_back(y + part.positions[i + 1]);
    out.positions.push_back(z - px * s + pz * c);
    const double nx = part.normals[i];
    const double nz = part.normals[i + 2];
    out.normals.push_back(nx * c + nz * s);
    out.normals.push_back(part.normals[i + 1]);
    out.normals.push_back(-nx * s + nz * c);
  }
  out.uvs.insert(out.uvs.end(), part.uvs.begin(), part.uvs.end());
  out.colors.insert(out.colors.end(), part.colors.begin(), part.colors.end());
  for (uint32_t idx : part.indices) out.indices.push_back(base + idx);
}

struct Result { MeshBuilder mesh; int n = 0; std::vector<Seat> seats; std::vector<fine::Mark> fine; std::vector<std::array<double, 8>> fronts; std::vector<int> rows; };   // fine: (port) the tables, chairs and planters furniture_port.h draws

/**
 * :296 buildTerraces: `buildings` and `edges` are the 3x3 tiles' (nearOf), `pois` the tile's own. `heightAt` is the terrain's, `ground(x, z)` the drawn ground (see the file head).
 * `wantSeats`: the TS's `seats` array was given (the chairs somebody sits in are listed, and their tables get a cup, a glass or a plate).
 */
template <class HeightAt, class Ground>
inline Result buildTerraces(const std::vector<const PackedBuilding*>& buildings, const std::vector<const PackedEdge*>& edges, const std::vector<PackedPoi>& pois,
                            const HeightAt& heightAt, const Ground& ground, bool wantSeats) {
  Result R;
  MeshBuilder& out = R.mesh;
  std::vector<PackedEdge> street;  // :297 !foot && !tunnel && (layer ?? 0) >= 0
  for (const PackedEdge* e : edges) if (!e->foot && !e->tunnel && (e->layer ? *e->layer : 0) >= 0) street.push_back(*e);
  const StreetIndex streets = streetIndex(street);
  // :298 the buildings at ground level, bucketed in 100 m cells by their first point
  std::unordered_map<std::string, std::vector<const PackedBuilding*>> lookup;
  for (const PackedBuilding* b : buildings) {
    if ((b->minHeight ? *b->minHeight : 0) > 2) continue;
    const Flat& r = b->ring;
    lookup[frontageKey(std::floor(r[0] / 100), std::floor(r[1] / 100))].push_back(b);
  }
  int n = 0;
  for (const PackedPoi& poi : pois) {
    if (poi.kind != "food") continue;
    // :316 the front of the building the café is in: the nearest street-facing wall within 14 m of the point
    struct Front { double x, z, nx, nz, len, depth, ux, uz; };
    std::optional<Front> best;
    double bestD = 14;
    const double gx = std::floor(poi.x / 100);
    const double gz = std::floor(poi.z / 100);
    for (int dz = -1; dz <= 1; dz++) {
      for (int dx = -1; dx <= 1; dx++) {
        auto it = lookup.find(frontageKey(gx + dx, gz + dz));
        if (it == lookup.end()) continue;
        for (const PackedBuilding* b : it->second) {
          const std::vector<XZ> ring = unpackPoints(b->ring);
          for (size_t i = 0; i < ring.size(); i++) {
            const XZ& a = ring[i];
            const XZ& c = ring[(i + 1) % ring.size()];
            const double ex = c.x - a.x;
            const double ez = c.z - a.z;
            const double len = jsHypot({ex, ez});
            if (len < 4) continue;
            const double t = jsMax(0.15, jsMin(0.85, ((poi.x - a.x) * ex + (poi.z - a.z) * ez) / (len * len)));
            const double px = a.x + ex * t;
            const double pz = a.z + ez * t;
            const double d = jsHypot({poi.x - px, poi.z - pz});
            if (d >= bestD) continue;
            const double nx = ez / len;
            const double nz = -ex / len;
            const std::optional<double> depth = pavementDepth(streets, px, pz, nx, nz);
            if (!depth) continue;
            bestD = d;
            best = Front{px, pz, nx, nz, len, *depth, ex / len, ez / len};
          }
        }
      }
    }
    if (!best) continue;
    // :344 at least a metre and a half of pavement left between the tables and the kerb
    const double usable = best->depth - 1.5;
    if (usable < 1.1) continue;
    const int rows = usable >= 2.6 ? 2 : 1;
    const double along = jsMin(best->len * 0.7, 9);
    const double per = jsMax(1, std::floor(along / 1.6));
    uint32_t seed = (uint32_t)imul((double)(toInt32(jsRound(poi.x * 10)) ^ imul(jsRound(poi.z * 10), 0x27d4eb2d)), 0x9e3779b1);
    auto rnd = [&seed]() -> double { seed = (uint32_t)imul((double)(int32_t)(seed ^ (seed >> 15)), 0x2c1b3c6d); return (double)seed / 4294967296.0; };
    const Rgb3& topColour = TOP[(long)std::floor(rnd() * 3)];
    const long weaveI = (long)std::floor(rnd() * 13);
    const Rgb3& weave = WEAVE[weaveI];
    long patI = (long)std::floor(rnd() * 13);
    if (patI == weaveI) patI = (weaveI + 5) % 13;
    const Rgb3& pattern = WEAVE[patI];
    MeshBuilder t; fine::fresh(t);
    table(t, topColour);
    MeshBuilder ch; fine::fresh(ch);
    chair(ch, weave, pattern);
    // :355 the box balls in their pots that close a terrace's ends
    MeshBuilder pot;
    boxwoodPot(pot, jsRound(poi.x * 3 + poi.z * 5));
    const bool pots = rnd() < 0.75;
    // :358 chairs face the street (+normal): heading so that local +z is the wall's outward normal
    const double face = jsAtan2(best->nx, best->nz);
    const double along2 = jsAtan2(best->ux, best->uz);
    double tx = 0, tz = 0, ty = 0;
    bool taken = false;
    const Front& B = *best;
    auto place = [&](double cx, double cz, double h) {
      // :367 on the table's ground, following the slope from there
      const double y = ty + heightAt(cx, cz) - heightAt(tx, tz);
      const double yaw = h + (rnd() - 0.5) * 0.16;
      stamp(out, ch, cx, y, cz, yaw);
      if (!wantSeats || !taken) return;
      const double hh = std::fmod(jsSin(cx * 91.7 + cz * 47.3) * 43758.5453, 1.0);
      const double u = std::fabs(hh);
      if (u > CHAIR_TAKEN) return;
      R.seats.push_back({cx, y, cz, yaw, tx, ty, tz});
      MeshBuilder dishPart; fine::fresh(dishPart);
      dish(dishPart, std::fmod(u / CHAIR_TAKEN * 7.13, 1.0));
      // :378 on the table, a hand's reach in from its edge toward the chair
      const double dx = cx - tx, dz = cz - tz, d = jsOr1(jsHypot({dx, dz}));
      stamp(out, dishPart, tx + (dx / d) * 0.15, ty, tz + (dz / d) * 0.15, yaw);
    };
    if (pots) {
      for (double sd : {-1.0, 1.0}) {
        const double a = sd * (along / 2 + 0.45);
        const double x = B.x + B.ux * a + B.nx * 0.75;
        const double z = B.z + B.uz * a + B.nz * 0.75;
        stamp(out, pot, x, ground(x, z), z, 0);
      }
    }
    // :395 the board on the pavement
    const double seedC = jsRound(poi.x * 7 + poi.z * 11);
    if (rnd() < 0.7) {
      const double sd = rnd() < 0.5 ? -1 : 1;
      const double a = sd * (along / 2 + 1.1);
      const double x = B.x + B.ux * a + B.nx * 1.2;
      const double z = B.z + B.uz * a + B.nz * 1.2;
      MeshBuilder b; fine::fresh(b);
      cafeBoard(b, seedC);
      stamp(out, b, x, ground(x, z), z, jsAtan2(B.ux, B.uz) + (rnd() - 0.5) * 0.3);
    }
    const double edge = 0.9 + (rows - 1) * 1.45 + 0.9;
    R.fronts.push_back({B.x, B.z, B.ux, B.uz, B.nx, B.nz, along, B.depth}); R.rows.push_back(rows);   // (port) for the garlands (night_lights.hpp)
    // (port) glass wings at the ends, their dice their own: the TS's stay in step
    if (fine::collecting && along >= WING_LEAST && fine::pick(seedC + 17, 100) < WING_SHARE * 100) {
      static const fine::Tint FRAME[5] = {{.035, .038, .04}, {.05, .13, .09}, {.20, .035, .035}, {.17, .095, .05}, {.05, .08, .15}}; const fine::Tint f = FRAME[fine::pick(seedC + 23, 5)], brass{.55, .40, .16};
      for (double sd : {-1.0, 1.0}) for (int r = 0; r < rows; r++) { const double a = sd * (along / 2 + 0.08), o = 0.22 + r * 1.31, x = B.x + B.ux * a + B.nx * o, z = B.z + B.uz * a + B.nz * o; fine::mark(out, fine::TERRACE_SCREEN, x, ground(x, z), z, face, f, brass); }
    }
    else if (fine::collecting && along >= WING_LEAST && fine::pick(seedC + 29, 100) < fence::FENCE_DENSITY * IRON_SHARE * 100) {   // or low iron there (fences.hpp)
      fine::Tint c; fence::paint(5, seedC, c.data()); for (double sd : {-1.0, 1.0}) { const double a = sd * (along / 2 + 0.10), D = rows * 1.31, h = D / rows / 2; for (int r = 0; r <= rows; r++) for (int q = 0; q < (r < rows ? 2 : 1); q++) { const double o = 0.16 + (r + q * .5) * 1.31, x = B.x + B.ux * a + B.nx * o, z = B.z + B.uz * a + B.nz * o; fine::mark(out, fine::FENCE + (q ? 5 : 6), x, ground(x, z), z, std::atan2(B.ux, B.uz), c, c, .85, q ? h : 1); } }
    }
    if (rows == 2 && rnd() < 0.35 && edge < B.depth - 1.2) {
      MeshBuilder j; fine::fresh(j);
      jardiniere(j, seedC + 3);
      for (double a = -along / 2 + 0.7; a <= along / 2 - 0.6; a += 1.45) {
        const double x = B.x + B.ux * a + B.nx * edge;
        const double z = B.z + B.uz * a + B.nz * edge;
        stamp(out, j, x, ground(x, z), z, jsAtan2(B.ux, B.uz));
      }
    }
    for (int r = 0; r < rows; r++) {
      const double off = 0.9 + r * 1.45;
      for (int i = 0; i < (int)per; i++) {
        const double a = -along / 2 + (i + 0.5) * (along / per);
        const double x = B.x + B.ux * a + B.nx * off;
        const double z = B.z + B.uz * a + B.nz * off;
        tx = x;
        tz = z;
        ty = ground(x, z);
        stamp(out, t, x, ty, z, 0);
        taken = std::fabs(std::fmod(jsSin(x * 12.9898 + z * 78.233) * 43758.5453, 1.0)) < OCCUPANCY;
        if (rnd() < 0.9) {
          for (double sd : {-1.0, 1.0}) place(x + B.ux * sd * 0.34 - B.nx * 0.46, z + B.uz * sd * 0.34 - B.nz * 0.46, face - sd * 0.26);
        } else {
          // :433 across the table, along the front, each turned a little toward the street
          for (double sd : {-1.0, 1.0}) place(x + B.ux * sd * 0.5, z + B.uz * sd * 0.5, along2 + (sd > 0 ? M_PI : 0) + sd * 0.35);
        }
      }
    }
    n++;
  }
  R.n = n; R.fine = fine::take(R.mesh);
  return R;
}

}  // namespace terraces
}  // namespace geo
