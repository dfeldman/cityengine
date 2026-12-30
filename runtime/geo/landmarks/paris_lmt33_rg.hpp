// lmT33: rivegauche/common.ts helpers the ported header paris_rivegauche_common.hpp leaves out (loft, ringAt, cap). `// common.ts:N`. Names in geo::lmt29::rg.
#pragma once
#include "paris_rivegauche_common.hpp"

namespace geo {
namespace lmt29 {
namespace rg {
// common.ts:51
inline void loft(MeshBuilder& out, const Ring& a, double ya, const Ring& b, double yb, const Rgb& c, double tag = 0) {
  const P2 m = rivegauche_ts::centroid(a);
  const V3 inner = {m.x, (ya + yb) / 2, m.z};
  for (size_t i = 0; i < a.size(); i++) {
    const size_t j = (i + 1) % a.size();
    rivegauche_ts::panel(out, {{V3{a[i].x, ya, a[i].z}, V3{a[j].x, ya, a[j].z}, V3{b[j].x, yb, b[j].z}, V3{b[i].x, yb, b[i].z}}}, inner, c, tag);
  }
}
// common.ts:66 A flat lid on any plan.
inline void cap(MeshBuilder& out, const Ring& ring, double y, const Rgb& c, double tag = 0) {
  capPolygonWithHoles(out, rivegauche_ts::wound({ring}), y, c, tag);
}
}  // namespace rg
}  // namespace lmt29
}  // namespace geo
