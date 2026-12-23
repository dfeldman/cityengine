// painted_water.hpp — PORT-ONLY. The TypeScript's fountains and basins are lidded with flat faces painted the colour of water (95 builders, each its own WATER constant).
// Under the traced light those read as blue lino. Here every level face of such a colour leaves the landmark's mesh and becomes a real pool (shaders/water-pool.gdshaderinc): ripples, sky and buildings in it.
#pragma once
#include <cmath>
#include <functional>
#include <string>
#include "mesh_builder.hpp"
#include "tune.hpp"
namespace geo {
namespace painted_water {
inline bool ON = false;   // the game turns it on (godot/src/landmarks_port.cpp); the tests compare with the TypeScript's own meshes
inline thread_local std::function<double(double, double)> GROUND;   // the ground at (x, z) of the model being built, above its foot: for a part that stands far from the middle
TUNE(double, LEVEL, 0.98);    // how level a face must be: its normal's y
TUNE(double, SAME, 0.012);    // how near a colour must be to one of the table's, after the shade is taken out
TUNE(double, DEEP, 0.55);     // the pool's own colour, as a share of the painted one: the sky it mirrors is added to it
inline const double COLOURS[][3] = {   // every `WATER`, `water`, `POOL` in geo/landmarks (hex / 255)
    {0.08, 0.15, 0.14}, {0.1, 0.16, 0.24}, {0.13, 0.2, 0.21}, {0.13, 0.2, 0.22}, {0.16, 0.24, 0.24},
    {0.1765, 0.2667, 0.2824}, {0.18, 0.41, 0.42}, {0.18, 0.66, 0.74}, {0.2, 0.3, 0.27}, {0.22, 0.32, 0.3}, {0.2392, 0.3647, 0.4},
    {0.24, 0.38, 0.42}, {0.2471, 0.6196, 0.7569}, {0.2471, 0.6235, 0.8157}, {0.27, 0.38, 0.41}, {0.27, 0.56, 0.55}, {0.28, 0.42, 0.45},
    {0.2902, 0.4157, 0.3765}, {0.2902, 0.4314, 0.3765}, {0.3, 0.4, 0.42}, {0.3, 0.42, 0.46}, {0.3, 0.42, 0.48}, {0.32, 0.42, 0.45},
    {0.3451, 0.4471, 0.4784}, {0.36, 0.5, 0.56}, {0.3647, 0.5216, 0.5882}, {0.3647, 0.5804, 0.6588}, {0.3725, 0.4784, 0.3765}, {0.3725, 0.5412, 0.6039},
    {0.3725, 0.5451, 0.6275}, {0.3725, 0.5765, 0.6588}, {0.4, 0.55, 0.62}, {0.42, 0.56, 0.6}, {0.42, 0.58, 0.62}, {0.42, 0.58, 0.63},
    {0.4275, 0.5529, 0.5961}, {0.4275, 0.5608, 0.5961}, {0.4275, 0.5765, 0.6275}, {0.4353, 0.5412, 0.5882}, {0.4353, 0.5608, 0.5765}, {0.4353, 0.5608, 0.5804},
    {0.4353, 0.5647, 0.5882}, {0.4353, 0.5725, 0.6118}, {0.4353, 0.5765, 0.6588}, {0.4353, 0.5961, 0.6353}, {0.4353, 0.6392, 0.8}, {0.4784, 0.6039, 0.6353},
    {0.4902, 0.6039, 0.6275}, {0.4941, 0.6235, 0.651}, {0.498, 0.6392, 0.6784}, {0.498, 0.6588, 0.7216}, {0.5255, 0.6588, 0.6824}, {0.6235, 0.7059, 0.6588},
    {0.6627, 0.7647, 0.7961}};
/** only the builders that are fountains and basins: a glass roof or a zinc one can be the same grey-blue */
inline bool wet(const std::string& proc) { for (const char* w : {"ontaine", "ountain", "bassin", "Bassin", "basin", "Basin", "pool", "Pool", "piscine", "placeConcorde", "Lagoon", "lagoon", "Pond", "pond"}) if (proc.find(w) != std::string::npos) return true; return false; }
inline bool painted(double r, double g, double b) {
  for (const auto& c : COLOURS) { const double k = (r + g + b) / (c[0] + c[1] + c[2]), e = SAME * std::min(1.0, (r + g + b) / 1.4); if (k > 0.78 && k < 1.25 && std::abs(r - c[0] * k) < e && std::abs(g - c[1] * k) < e && std::abs(b - c[2] * k) < e) return b > r * 1.04; }
  return false;
}
inline int toPools(MeshBuilder& mb) {   // (after the drape: a draped basin's corners keep their own heights)
  auto &P = mb.positions, &N = mb.normals, &C = mb.colors; auto& I = mb.indices; const size_t n = P.size() / 3; if (!n || C.size() < n * 4) return 0; size_t out = 0; int made = 0;
  for (size_t t = 0; t + 2 < I.size(); t += 3) {
    const uint32_t v[3] = {I[t], I[t + 1], I[t + 2]}; bool is = true;
    for (int k = 0; k < 3 && is; k++) is = N[v[k] * 3 + 1] > LEVEL;
    is = is && (C[v[0] * 4 + 3] < 0.01 || C[v[0] * 4 + 3] > 0.99) && painted(C[v[0] * 4], C[v[0] * 4 + 1], C[v[0] * 4 + 2]);
    if (!is) { for (int k = 0; k < 3; k++) I[out++] = v[k]; continue; }
    const uint32_t a = v[0] * 4; water::Feature f; f.kind = water::Feature::Pool; f.y = P[v[0] * 3 + 1]; f.colour = {C[a] * DEEP, C[a + 1] * DEEP, C[a + 2] * DEEP};
    for (uint32_t k : v) f.ring.push_back({P[k * 3], P[k * 3 + 2], P[k * 3 + 1] - f.y}); mb.water.push_back(std::move(f)); made++;
  }
  I.resize(out); return made;
}
/** a draped model's own water rises with the ground under it, as its mesh does; lift(x, z): the ground there above the model's foot */
template <class Lift> void drape(MeshBuilder& mb, const Lift& lift) {
  for (water::Feature& f : mb.water) {
    if (f.kind == water::Feature::Pool) { for (water::XZp& q : f.ring) q.dy += lift(q.x, q.z); continue; }
    const bool sheet = f.kind == water::Feature::Sheet; const double d = sheet ? lift((f.a[0] + f.b[0]) / 2, (f.a[2] + f.b[2]) / 2) : lift(f.at[0], f.at[2]);
    if (sheet) { f.a[1] += d; f.b[1] += d; } else f.at[1] += d; if (f.hasLand) f.land += d;
  }
}
}  // namespace painted_water
}  // namespace geo
