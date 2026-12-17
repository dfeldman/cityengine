// lmT29: paris/soubise-court.ts (soubiseCourt). `// soubise-court.ts:N` tags. Names in geo::lmt29.
#pragma once
#include <algorithm>
#include <cmath>
#include <vector>
#include "fit.hpp"
#include "kit.hpp"
#include "models.hpp"
#include "../jsnum.hpp"
#include "../js_trig.hpp"

namespace geo {
namespace lmt29 {
// soubise-court.ts:15
inline void soubiseCourt(MeshBuilder& out, const Fit& fit) {
  const Rgb stone = hex("#cfc2a8");
  const Rgb trim = hex("#dacdb3");
  const Rgb dark = hex("#2e2d2b");
  const double hx = fit.hx, hz = fit.hz;
  const double g = 0.7;  // soubise-court.ts:23
  block(out, -hx, hx, -hz, hz, 0, 0.56, hex("#d2c7b0"));
  MeshBuilder q;
  { CourtFacadeOpts o; o.stone = stone; o.trim = trim; o.dark = dark; o.lucarnes = false; courtFacade(q, 2 * hx, 15, o); }
  const double fw = std::min(9.0, hx * 0.4);  // soubise-court.ts:28
  block(q, -fw, fw, -1.6, -0.18, g, 15, stone);
  for (double x : {-fw + 0.8, -fw + 2.0, fw - 2.0, fw - 0.8}) {
    column(q, x, -1.9, g, g + 7, 0.36, trim);
    column(q, x, -1.9, g + 7.4, g + 13.4, 0.32, trim);
  }
  block(q, -fw - 0.3, fw + 0.3, -2.4, -0.18, g + 7, g + 7.4, trim);
  block(q, -fw - 0.3, fw + 0.3, -2.4, -0.18, g + 13.4, g + 14.4, trim);
  pediment(q, -fw - 0.3, fw + 0.3, -2.4, g + 14.4, 3.2, 2.2, trim);
  archedPane(q, -1.62, 0, g, 2.6, 4.6, dark);
  archedPane(q, -1.62, 0, g + 8, 2.2, 4.2, dark);
  for (double x : {-fw, -fw * 0.5, 0.0, fw * 0.5, fw}) prism(q, x, -1.2, g + 14.4 + (x == 0 ? 3.2 : 1.2 - std::abs(x) / fw), g + 16.4 + (x == 0 ? 3.2 : 1.2 - std::abs(x) / fw), 0.3, 8, trim, 0, 0.2);
  block(q, -hx, hx, -0.8, 0, 15, 15.9, trim);  // soubise-court.ts:43
  for (double x = -hx + 3; x < hx - 2; x += 6) if (std::abs(x) > fw + 1) prism(q, x, -0.4, 15.9, 17.7, 0.28, 8, trim, 0, 0.18);
  placed(out, q, 0, 0, hz);
  const double inset = 3.6;  // soubise-court.ts:47
  struct XZ { double x, z; };
  std::vector<XZ> path;
  const double r = std::min(10.0, hx * 0.35);
  const double xs = hx - inset;
  const double zs = hz - inset;
  path.push_back({-xs, zs});
  path.push_back({-xs, -zs + r});
  for (int k = 1; k <= 6; k++) { const double a = ((double)k / 6) * (M_PI / 2); path.push_back({-xs + r - jsCos(a) * r, -zs + r - jsSin(a) * r}); }
  path.push_back({xs - r, -zs});
  for (int k = 1; k <= 6; k++) { const double a = ((double)k / 6) * (M_PI / 2); path.push_back({xs - r + jsSin(a) * r, -zs + r - jsCos(a) * r}); }
  path.push_back({xs, zs});
  std::vector<double> lengths = {0};
  for (size_t i = 1; i < path.size(); i++) lengths.push_back(lengths[i - 1] + jsHypot({path[i].x - path[i - 1].x, path[i].z - path[i - 1].z}));
  const double total = lengths.back();
  auto at = [&](double d) -> XZ {  // soubise-court.ts:58
    size_t i = 1;
    while (i < lengths.size() - 1 && lengths[i] < d) i++;
    const double t = (d - lengths[i - 1]) / std::max(1e-6, lengths[i] - lengths[i - 1]);
    return {path[i - 1].x + (path[i].x - path[i - 1].x) * t, path[i - 1].z + (path[i].z - path[i - 1].z) * t};
  };
  const double colH = 6.2;  // soubise-court.ts:64
  for (double d = 0; d <= total; d += 3.2) {
    const XZ p = at(d);
    if (std::abs(p.x) < 5 && p.z < -zs + 1) continue;
    const XZ p2 = at(std::min(total, d + 0.8));
    column(out, p.x, p.z, g, g + colH, 0.3, trim);
    column(out, p2.x, p2.z, g, g + colH, 0.3, trim);
  }
  for (size_t i = 1; i < path.size(); i++) {  // soubise-court.ts:72
    const XZ a = path[i - 1];
    const XZ b = path[i];
    beam(out, {a.x, g + colH + 0.45, a.z}, {b.x, g + colH + 0.45, b.z}, 0.55, stone, 0.45);
    beam(out, {a.x, g + colH + 1.35, a.z}, {b.x, g + colH + 1.35, b.z}, 0.2, trim, 0.45);
  }
  block(out, -5, 5, -zs - 1.2, -zs + 0.6, 0, 10.5, stone);  // soubise-court.ts:79
  archedPane(out, -zs - 1.22, 0, g, 4.4, 7, dark);
  pediment(out, -5.3, 5.3, -zs - 1.4, 10.5, 2.4, 2, trim);
}
}  // namespace lmt29
}  // namespace geo
