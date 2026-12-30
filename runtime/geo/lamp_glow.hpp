// lamp_glow.hpp — src/render/lamp-glow.ts: the street lamps' light after dark. Line-by-line port of lampGlowMesh (the pure geometry) and its call site at city.ts:6802.
// The lights themselves are collected by placeModel (city_helpers.hpp, city.ts:647) into LAMP_SINK[&furniture] when glowWanted(); the cobra-on-pole lights by city_clutter.hpp.
// No time-of-day fade and no distance/count culling exist in the TS: NIGHT is fixed before the city is built, the mesh is built once per tile and drawn additively with the
// `night` and `fogDensity` uniforms set once from the look (godot: look_port.h / ground_port.h, shaders/lamp-glow.gdshader).
#pragma once
#include "tune.hpp"
#include <atomic>
#include <algorithm>
#include <array>
#include <cmath>
#include <optional>
#include <vector>
#include "city_helpers.hpp"
#include "js_trig.hpp"
#include "tile_build.hpp"

#include <map>
#include <mutex>
namespace geo {
namespace lampglow {
// tunables (lamp-glow.ts:26-36)
TUNE(double, POOL_PER_HEIGHT, 0.72);  // the pool's radius as a share of the head's height
TUNE(double, POOL_MIN, 2.6); TUNE(double, POOL_MAX, 7.5);
TUNE(double, POOL_LIFT, 0.2);         // above the terrain
constexpr int POOL_SIDES = 14;
TUNE(double, POOL_CENTRE, 0.5);       // additive brightness at the pool's centre at full night
TUNE(double, POOL_MID, 0.26);         // ... at half the radius
TUNE(double, HALO_R, 0.85);           // the halo quad's half-size, metres
TUNE(double, HALO_GAIN, 0.55);
constexpr std::array<double, 3> WARM_WHITE{1.0, 0.84, 0.62};  // ~3000 K LED
constexpr std::array<double, 3> SODIUM{1.0, 0.62, 0.28};
}  // namespace lampglow

/** facade-material.ts:951 NIGHT as lamp-glow.ts reads it: the caller sets it (0 by day) before building a tile; the port's daylight.hpp State::NIGHT is the source. */
inline double LAMP_NIGHT = 0;
/** lamp-glow.ts:92 whether lights are worth collecting at all: only after dark */
inline bool glowWanted() { return LAMP_NIGHT > 0; }
inline bool LAMP_PLACES = false;   // PORT-ONLY: note where the lamps stand by day too (the steaming vents are put beside them, godot/src/air_port.h); no glow is built from it

/**
 * lamp-glow.ts:99 lampGlowMesh: the tile's glow geometry (positions, 4-float colours [rgb, halo half-size], 2-float uvs, indices; no normals), or an empty builder
 * (by day, or with no lamps). `heightAt` is the terrain the furniture stands on. Per lamp: the pool (centre, mid ring, rim; 14 sides, draped vertex by vertex)
 * then the halo (four vertices all at the head, spread by the shader).
 */
template <class HeightAt>
inline MeshBuilder lampGlowMesh(const std::vector<LampLight>& lights, HeightAt&& heightAt) {
  using namespace lampglow;
  MeshBuilder m;
  if (!glowWanted() || lights.empty()) return m;
  auto& pos = m.positions; auto& col = m.colors; auto& uv = m.uvs; auto& idx = m.indices;
  using C3 = std::array<double, 3>;
  auto v = [&](double x, double y, double z, const C3& c, double a, double u = 0, double w = 0) -> uint32_t {
    pos.insert(pos.end(), {x, y, z}); col.insert(col.end(), {c[0], c[1], c[2], a}); uv.insert(uv.end(), {u, w});
    return (uint32_t)(pos.size() / 3 - 1);
  };
  for (const LampLight& L : lights) {
    const double warm = L.warm ? *L.warm : 0;  // L.warm ?? 0
    C3 tint;
    for (size_t i = 0; i < 3; i++) tint[i] = WARM_WHITE[i] + (SODIUM[i] - WARM_WHITE[i]) * warm;
    auto scale = [&](double s) { return C3{tint[0] * s, tint[1] * s, tint[2] * s}; };
    const double g0 = heightAt(L.x, L.z);
    // the pool: centre, a mid ring, the rim
    const double R = L.r ? *L.r : std::min(POOL_MAX, std::max(POOL_MIN, L.h * POOL_PER_HEIGHT));
    const uint32_t c = v(L.x, g0 + POOL_LIFT, L.z, scale(POOL_CENTRE), 0);
    std::array<uint32_t, POOL_SIDES> mid{}, rim{};
    for (int j = 0; j < POOL_SIDES; j++) {
      const double a = ((double)j / POOL_SIDES) * M_PI * 2;
      const double s = jsSin(a), co = jsCos(a);
      const double mx = L.x + s * R * 0.5, mz = L.z + co * R * 0.5;
      const double rx = L.x + s * R, rz = L.z + co * R;
      mid[(size_t)j] = v(mx, heightAt(mx, mz) + POOL_LIFT, mz, scale(POOL_MID), 0);
      rim[(size_t)j] = v(rx, heightAt(rx, rz) + POOL_LIFT, rz, C3{0, 0, 0}, 0);
    }
    for (int j = 0; j < POOL_SIDES; j++) {
      const size_t a = (size_t)j, b = (size_t)((j + 1) % POOL_SIDES);
      idx.insert(idx.end(), {c, mid[a], mid[b], mid[a], rim[a], rim[b], mid[a], rim[b], mid[b]});
    }
    // the halo: four vertices all at the head
    const double hy = g0 + L.h;
    const C3 hc = scale(HALO_GAIN);
    const uint32_t q0 = v(L.x, hy, L.z, hc, HALO_R, -1, -1), q1 = v(L.x, hy, L.z, hc, HALO_R, 1, -1), q2 = v(L.x, hy, L.z, hc, HALO_R, 1, 1), q3 = v(L.x, hy, L.z, hc, HALO_R, -1, 1);
    idx.insert(idx.end(), {q0, q1, q2, q0, q2, q3});
  }
  return m;
}

/** The lamps of the tiles near the rider, for the traced light (godot/src/lamp_port.h feed()): world x, height, z, warm 0..1. Workers put, the main thread reads. */
struct LampAt { float x, y, z, warm; float part = 1; bool always = false; };   // part: of a street lamp; under 1 a lantern in a covered walk
struct LampBook { std::mutex mu; std::map<std::string, std::vector<LampAt>> tiles; std::atomic<int> version{0}; };
inline LampBook& lampBook() { static LampBook b; return b; }
/** city.ts:6798-6803 the call site: after the `street:k` mesh, the tile's lamps (LAMP_SINK of the furniture builder) become one `lampglow:k` mesh (group building, material lampGlow). */
inline void lampGlowTile(City& c, TileBuild& T, const MeshBuilder& furniture) {
  auto it = LAMP_SINK.find(&furniture);
  if (it == LAMP_SINK.end()) return;
  MeshBuilder g = lampGlowMesh(it->second, [&c](double x, double z) { return c.terrain->heightAt(x, z); });
  { std::vector<LampAt> at; for (const LampLight& L : it->second) at.push_back({(float)L.x, (float)(c.terrain->heightAt(L.x, L.z) + L.h), (float)L.z, (float)(L.warm ? *L.warm : 0)}); LampBook& b = lampBook(); std::lock_guard<std::mutex> g(b.mu); b.tiles[T.k] = std::move(at); b.version++; }
  LAMP_SINK.erase(it);
  if (g.indices.empty()) return;
  T.push("lampglow:" + T.k, GROUP::building, "lampGlow", std::move(g));
}

}  // namespace geo
