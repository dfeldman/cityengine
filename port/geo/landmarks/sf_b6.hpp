// agent sfB6: aggregator for the SF placed-builder families ported on 2026-12-16 (one wiring point in test, golden and Godot).
#pragma once
#include "sf_art.hpp"

namespace geo {
namespace sf_b6_ts {
inline bool has(const std::string& key) { return sf_art_ts::has(key); }
inline bool build(const std::string& key, MeshBuilder& out, const Fit& fit) {
  if (sf_art_ts::build(key, out, fit)) return true;
  return false;
}
}  // namespace sf_b6_ts
}  // namespace geo
