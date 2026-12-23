// metrosigns.hpp — port of src/render/metrosigns.ts, the geometry only: the two faces of the "METROPOLITAIN" panel on each
// Guimard métro entrance (models.hpp guimardEntrance), in the model's own frame (+z along the heading, +x to its side).
// The lettering texture and its unshaded alpha material are Godot's (render/metrosigns.ts signMaterial; quickmarks_port.cpp).
// Line-by-line, `// metrosigns.ts:<line>`.
#pragma once
#include <algorithm>
#include <cmath>
#include <functional>
#include <optional>
#include <vector>
#include "layers.hpp"
#include "landmarks/models.hpp"

namespace geo {
namespace metrosigns {

struct Spot { double x = 0, z = 0, heading = 0; };
using HeightAt = std::function<double(double, double)>;
using IsGuimard = std::function<bool(double, double)>;
using SpotAt = std::function<std::optional<Spot>(double, double)>;

// metrosigns.ts:21 metroSignsLayer.build(near) -> buildMetroSigns: the entrances in the tile that are Guimard and have a spot
inline MeshBuilder build(const Near& near, const HeightAt& heightAt, const IsGuimard& isGuimard, const SpotAt& spot) {
  MeshBuilder out;
  std::vector<Spot> at;
  for (const PackedFurniture& f : near.tile->furniture) {
    if (f.kind != "metro" || !isGuimard(f.x, f.z)) continue;
    if (auto s = spot(f.x, f.z)) at.push_back(*s);
  }
  if (at.empty()) return out;
  for (const Spot& m : at) {
    const double s = std::sin(m.heading);
    const double c = std::cos(m.heading);
    // the model's local frame: +z along the heading (the open end), +x to its side
    const auto p = [&](double lx, double ly, double lz) -> V3 { return {m.x + lx * c + lz * s, ly, m.z - lx * s + lz * c}; };
    const double y = heightAt(m.x, m.z) + 0.15 + 2.32;
    const double w = 0.72;
    const double h = 0.158;
    const std::array<V2, 4> uv = {V2{1, 1}, V2{0, 1}, V2{0, 0}, V2{1, 0}}  /* (port: the picture's top is v = 0 here; as in the TS it hung upside down) */;
    // front (+z) face, and the back face read the right way round from behind
    std::array<V3, 4> front = {p(-w, y - h, 2.08), p(w, y - h, 2.08), p(w, y + h, 2.08), p(-w, y + h, 2.08)};
    std::reverse(front.begin(), front.end());
    out.quad(front, {s, 0, c}, uv, {1, 1, 1}, 1);
    std::array<V3, 4> back = {p(w, y - h, 2.02), p(-w, y - h, 2.02), p(-w, y + h, 2.02), p(w, y + h, 2.02)};
    std::reverse(back.begin(), back.end());
    out.quad(back, {-s, 0, -c}, uv, {1, 1, 1}, 1);
  }
  return out;
}

}  // namespace metrosigns
}  // namespace geo
