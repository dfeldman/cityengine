// landmarks/fit.ts — what a procedural landmark is fitted to. Line-by-line port of the interface (src/render/landmarks/fit.ts).
#pragma once
#include <functional>
#include <optional>
#include "../mesh_builder.hpp"

namespace geo {

struct Fit {
  double hx = 0, hz = 0, height = 0;                 // fit.ts: half-length along local x, half-width across local z, metres
  std::optional<Ring> ring;                          // the footprint in the model's own frame, anticlockwise
  std::optional<std::vector<Ring>> holes;            // the footprint's courtyards (an OSM multipolygon's inner rings)
  std::optional<double> grade;                       // ground at the middle of the front (0, -hz) above the model's base
  std::function<double(double, double)> groundAt;    // ground at a point of the model's frame above the base (empty = absent)
  std::function<P2(double, double)> toLocal;         // a world point (x, z) in the model's frame (empty = absent)
  std::optional<double> baseY;                       // the city y of the model's origin
  std::optional<std::vector<P2>> bare;               // faces another model covers, outward unit normals in the model's frame
};

}  // namespace geo
