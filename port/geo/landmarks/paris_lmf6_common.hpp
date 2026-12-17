// lmF6 shared bits: the TS spreads `[...en(nu, nv), z] as V3`; here hn(en, z). Names in geo::lmf6.
#pragma once
#include "paris_catholic_common.hpp"

namespace geo {
namespace lmf6 {
using enframe::EN;
using catholic_ts::ChurchKit;
using catholic_ts::Pt2;
using std::vector;
inline V3 hn(const EN& e, double z) { return {e[0], e[1], z}; }
}  // namespace lmf6
}  // namespace geo
