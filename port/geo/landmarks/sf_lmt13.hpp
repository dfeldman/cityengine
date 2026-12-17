// lmT13 dispatch: SF notable.ts builders. Wired once into landmarks_test.cpp and landmarks_port.cpp; a header is added only after it compiles
// and its golden keys resolve. Namespace geo::lmt13.
#pragma once
#include <string>
#include "sf_notable_b.hpp"
#include "sf_notable_c.hpp"
#include "sf_notable_d.hpp"
#include "sf_notable_e.hpp"
#include "sf_notable_f.hpp"
#include "sf_notable_g.hpp"
#include "sf_notable_h.hpp"

namespace geo {
namespace lmt13 {
inline bool has(const std::string& key) { return sf_notable_b_ts::has(key) || sf_notable_c_ts::has(key) || sf_notable_d_ts::has(key) || sf_notable_e_ts::has(key) || sf_notable_f_ts::has(key) || sf_notable_g_ts::has(key) || sf_notable_h_ts::has(key); }
inline bool build(const std::string& key, MeshBuilder& out, const Fit& fit) {
  if (sf_notable_b_ts::build(key, out, fit)) return true;
  if (sf_notable_c_ts::build(key, out, fit)) return true;
  if (sf_notable_d_ts::build(key, out, fit)) return true;
  if (sf_notable_e_ts::build(key, out, fit)) return true;
  if (sf_notable_f_ts::build(key, out, fit)) return true;
  if (sf_notable_g_ts::build(key, out, fit)) return true;
  if (sf_notable_h_ts::build(key, out, fit)) return true;
  return false;
}
}  // namespace lmt13
}  // namespace geo
