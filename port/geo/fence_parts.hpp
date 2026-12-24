// fence_parts.hpp — PORT-ONLY: fences by the panel, own shapes. A panel is 2 m along x about the origin, foot at y 0, its kerb and feet .4 deeper so that it can step down a slope.
// A post stands at every joint and end. near: every bar; far: one flat field of the NET surface (furniture.gdshaderinc: a calm scatter from afar) between solid rails.
// Each part has its country: Paris SPEAR SQUARE HOOPS; San Francisco AREA AREA_GATE PICKET BOARDS RAIL; CHAIN both. TINT_IRON is the mark's colour a.
#pragma once
#include "furniture_fine.hpp"

namespace geo {
namespace fence {
enum Part : int { SPEAR = 0, SPEAR_POST, SQUARE, SQUARE_POST, HOOPS, AREA, AREA_POST, AREA_GATE, PICKET, PICKET_POST, BOARDS, CHAIN, CHAIN_POST, RAIL, RAIL_POST, PARTS };
inline const char* partName(int p) { static const char* n[] = {"spear", "spear post", "square", "square post", "hoops", "area", "area post", "area gate", "picket", "picket post", "boards", "chain", "chain post", "rail", "rail post"}; return n[p]; }
using namespace fine;
/** a small fixed unevenness of bar k: -1 .. 1 */
inline double odd(int k) { const double q = std::sin(k * 12.9898 + 4.1) * 43758.5453; return 2 * (q - std::floor(q)) - 1; }
inline void bars(Piece& m, int n, double half, double y0, double y1, double r, Mat q, Mat rust, double head) {
  for (int k = 0; k < n; k++) { const double x = -half + (k + .5) * 2 * half / n + odd(k) * .003, h = y1 + odd(k + 40) * .004;
    m.block({x, (y0 + h) / 2, 0}, r, (h - y0) / 2, r, 0, q); m.block({x, y0 + .02, 0}, r * 1.5, .02, r * 1.5, 0, rust);
    if (head > 0) m.lathe({x, h - .01, 0}, {0, 1, 0}, {{0, r}, {.012, r * 1.9}, {.03, r * 1.3}, {.055, r * 2.1}, {head, 0}}, 5, q); }
}
inline void field(Piece& m, double half, double y0, double y1, Mat net) { m.block({0, (y0 + y1) / 2, 0}, half, (y1 - y0) / 2, .004, 0, net); }
inline Piece build(int part, bool near) {
  Piece m(near); const Mat p = m.look(TINT_IRON), rust = m.look(IRON, .20, .085, .04), st = m.look(STONE, .50, .48, .43), net = m.look(NET, .05, .06, .055), gal = m.look(GALV, .55, .56, .56), wood = m.look(TINT), gnet = m.look(NET, .42, .43, .43);
  const auto rail = [&](double y, double h, double t, Mat q) { m.block({0, y, 0}, 1, h, t, 0, q); };
  switch (part) {
    case SPEAR: m.block({0, -.06, 0}, 1, .34, .15, near ? .02 : 0, st); rail(.40, .018, .018, p); rail(1.52, .018, .018, p); if (near) bars(m, 15, 1, .28, 1.68, .010, p, rust, .13); else field(m, 1, .42, 1.74, net); break;
    case SPEAR_POST: m.block({0, -.05, 0}, .19, .36, .19, near ? .02 : 0, st); m.block({0, 1.02, 0}, .035, .72, .035, near ? .006 : 0, p); if (near) m.turned({0, 1.74, 0}, {{0, .05}, {.03, .055}, {.05, .03}, {.09, .05}, {.13, .052}, {.18, .03}, {.21, 0}}, 12, p); break;
    case SQUARE: rail(.14, .016, .013, p); rail(1.02, .016, .013, p); rail(1.16, .013, .016, p); if (near) { bars(m, 17, 1, .10, 1.16, .0085, p, rust, 0); for (int k = 0; k < 8; k++) m.lathe({-1 + (k + .5) / 4, 1.09, -.006}, {0, 0, 1}, {{0, .05}, {.012, .05}, {.012, .036}, {0, .036}}, 12, p, true); } else field(m, 1, .14, 1.16, net); break;
    case SQUARE_POST: m.block({0, .42, 0}, .024, .82, .024, near ? .005 : 0, p); if (near) { m.lathe({0, 1.24, 0}, {0, 1, 0}, {{0, .02}, {.02, .036}, {.045, .036}, {.07, 0}}, 10, p); m.block({0, .02, 0}, .05, .02, .05, 0, rust); } break;
    case HOOPS: for (int k = 0; k < 5; k++) { const double x = -.8 + k * .4, w = .27; Piece::Path q; const int n = near ? 10 : 4; q.push_back({x - w, -.25, 0}); for (int j = 0; j <= n; j++) { const double a = M_PI * j / n; q.push_back({x - w * std::cos(a), .16 + (.24 + .006 * odd(k)) * std::sin(a), .012 * (k % 2 ? 1 : -1)}); } q.push_back({x + w, -.25, 0}); m.tube(q, near ? .009 : .011, p, near ? 6 : 3, 1); } break;
    case AREA: rail(.12, .018, .014, p); rail(.92, .02, .022, p); if (near) { bars(m, 16, 1, -.2, .92, .009, p, rust, .10); } else field(m, 1, .12, 1.0, net); break;
    case AREA_POST: m.block({0, .35, 0}, .03, .75, .03, near ? .005 : 0, p); if (near) m.turned({0, 1.10, 0}, {{0, .04}, {.02, .045}, {.035, .02}, {.07, .045}, {.105, .045}, {.14, 0}}, 12, p); break;
    case AREA_GATE: for (double y : {.12, .92}) m.block({0, y, 0}, .45, .018, .014, 0, p); for (double x : {-.44, .44}) m.block({x, .52, 0}, .016, .46, .016, 0, p); if (near) { bars(m, 7, .43, .12, .92, .009, p, rust, .10); m.block({.40, .60, .02}, .035, .05, .018, .004, p); } else field(m, .45, .12, .98, net); break;
    case PICKET: for (double y : {.28, .80}) m.block({0, y, -.028}, 1, .040, .018, 0, wood); for (int k = 0; k < 14; k++) { const double x = -1 + (k + .5) / 7, h = 1.02 + .012 * odd(k); m.block({x, h / 2 + .02, 0}, .036, h / 2 - .02, .010, near ? .003 : 0, wood); if (near) { m.slice({{0, h, -.010}, {0, h, .010}, {0, h + .045, 0}}, x - .036, x + .036, {x, h + .01, 0}, wood, wood); } } break;
    case PICKET_POST: m.block({0, .36, -.075}, .045, .76, .045, near ? .006 : 0, wood); m.block({0, 1.13, -.075}, .058, .014, .058, 0, wood); break;
    case BOARDS: for (double y : {.3, 1.0, 1.6}) m.block({0, y, -.04}, 1, .045, .02, 0, wood); if (near) for (int k = 0; k < 14; k++) m.block({-1 + (k + .5) / 7, .72 + .008 * odd(k), .003 * odd(k + 9)}, .0695, 1.06, .010, .002, wood); else m.block({0, .72, 0}, 1, 1.06, .010, 0, wood); m.block({0, 1.80, -.01}, 1, .016, .05, 0, wood); m.block({-1, .72, -.09}, .045, 1.08, .045, 0, wood); break;
    case CHAIN: m.block({0, 2.36, 0}, 1, .021, .021, 0, gal); field(m, 1, .05, 2.34, gnet); if (near) m.block({0, .08 - .01, 0}, 1, .004, .004, 0, gal); break;
    case CHAIN_POST: m.turned({0, -.4, 0}, {{0, .03}, {2.78, .03}, {2.80, .038}, {2.84, .03}, {2.86, 0}}, 10, gal); break;
    case RAIL: for (double y : {.52, 1.02}) { Piece::Path q{{-1, y, 0}, {0, y - .006, 0}, {1, y, 0}}; m.tube(q, .024, gal, near ? 10 : 4, 1); } break;
    case RAIL_POST: m.turned({0, -.4, 0}, {{0, .028}, {1.42, .028}, {1.45, 0}}, near ? 10 : 6, gal); break;
  }
  return m;
}
}  // namespace fence
}  // namespace geo
