// lmSPa: shared bits of the SF showpieces (src/render/landmarks/sf/showpieces/*.ts). The edge frame (Fr, frameOf, P, pt, UV)
// is the one every showpiece file repeats; reused from lmT22's Russ port (sf_lmt22_russ.hpp).
#pragma once
#include "sf_lmt22_russ.hpp"

namespace geo {
namespace spa {
namespace common_ts {
using lmt22::russ_ts::Fr;
using lmt22::russ_ts::frameOf;
using lmt22::russ_ts::P;
using lmt22::russ_ts::pt;
using lmt22::russ_ts::UV;
/** `fit.ring && fit.ring.length >= 3 ? fit.ring : the fit's rectangle` */
inline Ring rawRing(const Fit& fit) {
  if (fit.ring && fit.ring->size() >= 3) return *fit.ring;
  return Ring{{-fit.hx, -fit.hz}, {fit.hx, -fit.hz}, {fit.hx, fit.hz}, {-fit.hx, fit.hz}};
}
}  // namespace common_ts
}  // namespace spa
}  // namespace geo
