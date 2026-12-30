// agent sfB6: aggregator for the SF placed-builder families ported on 2026-12-16 (one wiring point in test, golden and Godot).
#pragma once
#include "sf_art.hpp"
#include "sf_pedestals.hpp"
#include "sf_market_west_extra.hpp"
#include "sf_notable_a.hpp"
#include "sf_small_b7.hpp"
#include "sf_mission_bay_a.hpp"
#include "sf_mission_bay_b.hpp"
#include "sf_mission_bay_c.hpp"
#include "sf_mission_bay_d.hpp"
#include "sf_mission_bay_e.hpp"

namespace geo {
namespace sf_b6_ts {
inline bool has(const std::string& key) { return sf_art_ts::has(key) || sf_pedestals_ts::has(key) || sf_market_west_extra_ts::has(key) || sf_notable_a_ts::has(key) || sf_small_b7_ts::has(key) || sf_mission_bay_ts::has(key) || sf_mission_bay_b_ts::has(key) || sf_mission_bay_c_ts::has(key) || sf_mission_bay_d_ts::has(key) || sf_mission_bay_e_ts::has(key); }
inline bool build(const std::string& key, MeshBuilder& out, const Fit& fit) {
  if (sf_art_ts::build(key, out, fit)) return true;
  if (sf_pedestals_ts::build(key, out, fit)) return true;
  if (sf_market_west_extra_ts::build(key, out, fit)) return true;
  if (sf_notable_a_ts::build(key, out, fit)) return true;
  if (sf_small_b7_ts::build(key, out, fit)) return true;
  if (sf_mission_bay_ts::build(key, out, fit)) return true;
  if (sf_mission_bay_b_ts::build(key, out, fit)) return true;
  if (sf_mission_bay_c_ts::build(key, out, fit)) return true;
  if (sf_mission_bay_d_ts::build(key, out, fit)) return true;
  if (sf_mission_bay_e_ts::build(key, out, fit)) return true;
  return false;
}
}  // namespace sf_b6_ts
}  // namespace geo
