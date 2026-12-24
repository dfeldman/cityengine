// fence_parts.hpp — PORT-ONLY: fences by the panel, own shapes; included at the end of furniture_fine.hpp's parts. A panel is 2 m along x about the origin, foot at y 0, its kerb and feet .3 deeper so that it can step down a slope.
// A post stands at every joint and end. near (150 triangles at most): bars of three sides without caps, heads of three triangles. far: one upright field, its bars, rails and heads drawn by the shader as shares of
// the pixel (furniture.gdshaderinc, surface FENCE: crisp in the middle distance, an even veil from afar), at the same places as the near bars. The mark's colour a is the paint.
// Each part has its country: Paris SPEAR SQUARE HOOPS; San Francisco AREA AREA_GATE PICKET BOARDS RAIL; CHAIN both.
#pragma once
#include <functional>
namespace geo {
namespace fence {
enum Part : int { SPEAR = 0, SPEAR_POST, SQUARE, SQUARE_POST, HOOPS, AREA, AREA_POST, AREA_GATE, PICKET, PICKET_POST, BOARDS, CHAIN, CHAIN_POST, RAIL, RAIL_POST, BED_IRON, BED_ARCS, PARTS };   // BED_: all four sides round a street tree's open bed, about its middle, at true size (the mark's wide only shrinks it with its bed). BED_IRON San Francisco, BED_ARCS Paris
inline const char* partName(int p) { static const char* n[] = {"fence spear", "fence spear post", "fence square", "fence square post", "fence hoops", "fence area", "fence area post", "fence area gate", "fence picket", "fence picket post", "fence boards", "fence chain", "fence chain post", "fence rail", "fence rail post", "fence bed iron", "fence bed arches"}; return n[p]; }
using namespace fine;
enum Field { F_SPEAR = 0, F_SQUARE, F_AREA, F_RINGS, F_CHAIN };   // the shader's fw_ tables: bars a panel 14, 14, 14, rings, wire
inline double odd(int k) { const double q = std::sin(k * 12.9898 + 4.1) * 43758.5453; return 2 * (q - std::floor(q)) - 1; }
TUNE(double, BED_HALF, .775); TUNE(double, BED_TOP, .42); TUNE(double, BED_FOOT, .115);   // m: from the bed's middle to its fence (the widest kerb ends at .732); the upper rail; the lower one, clear of kerb and earth
TUNE(double, BED_BAR, .0075); TUNE(double, BED_RAIL, .012); TUNE(double, BED_RAIL_FAR, .021); TUNE(double, BED_ARC, .0085); TUNE(double, BED_ARC_FAR, .017); TUNE(double, PLAIN_BAR, .019); TUNE(double, PLAIN_RAIL, .024);   // half breadths, m; _FAR and PLAIN_: what stands beyond the full form, so broad that it still fills a pixel on a phone
/** an upright prism of n sides, open below; cap: its top */
inline void prism(Piece& m, P3 c, double y0, double y1, double r, int n, Mat q, double r1 = -1, double turn = M_PI / 2) { if (r1 < 0) r1 = r; for (int k = 0; k < n; k++) { const double a = turn + 2 * M_PI * k / n, b = turn + 2 * M_PI * (k + 1) / n, h = (a + b) / 2; const P3 A{c.x + r * std::cos(a), y0, c.z + r * std::sin(a)}, B{c.x + r * std::cos(b), y0, c.z + r * std::sin(b)}, N{std::cos(h), 0, std::sin(h)};
    if (r1 > 0) m.face(A, B, {c.x + r1 * std::cos(b), y1, c.z + r1 * std::sin(b)}, {c.x + r1 * std::cos(a), y1, c.z + r1 * std::sin(a)}, N, q); else { const uint32_t i = (uint32_t)m.v.size(); m.put(A, N, q); m.put(B, N, q); m.put({c.x, y1, c.z}, N, q); m.i.insert(m.i.end(), {i, i + 1, i + 2}); } } }
/** a bar along x: front, back and top, no ends, no belly */
inline void lie(Piece& m, double hx, double y, double z, double hy, double hz, Mat q) { m.face({-hx, y - hy, z + hz}, {hx, y - hy, z + hz}, {hx, y + hy, z + hz}, {-hx, y + hy, z + hz}, {0, 0, 1}, q); m.face({-hx, y - hy, z - hz}, {hx, y - hy, z - hz}, {hx, y + hy, z - hz}, {-hx, y + hy, z - hz}, {0, 0, -1}, q); m.face({-hx, y + hy, z + hz}, {hx, y + hy, z + hz}, {hx, y + hy, z - hz}, {-hx, y + hy, z - hz}, {0, 1, 0}, q); }
inline void stand(Piece& m, double x, double z, double y0, double y1, double r, Mat q) { prism(m, {x, 0, z}, y0, y1, r * 1.4142, 4, q, -1, M_PI / 4); m.face({x - r, y1, z - r}, {x + r, y1, z - r}, {x + r, y1, z + r}, {x - r, y1, z + r}, {0, 1, 0}, q); }
inline void field(Piece& m, double hx, double y0, double y1, int f) { m.face({-hx, y0, 0}, {hx, y0, 0}, {hx, y1, 0}, {-hx, y1, 0}, {0, 0, 1}, m.look(FENCE_FIELD, f / 255.0, 0, 0)); }
inline void bars(Piece& m, int n, double hx, double y0, double y1, double r, Mat q, double head) { for (int k = 0; k < n; k++) { const double x = -hx + (k + .5) * 2 * hx / n + odd(k) * .003, h = y1 + odd(k + 40) * .004; prism(m, {x, 0, 0}, y0, h, r * 1.2, 3, q); if (head > 0) prism(m, {x, 0, 0}, h - .015, h + head, r * 2.5, 3, q, 0); } }
inline void wire(Piece& m, const std::vector<P3>& p, double r, Mat q) { const uint32_t b = (uint32_t)m.v.size(); const int n = (int)p.size(); for (int j = 0; j < n; j++) { const P3 d = unit(p[(size_t)std::min(j + 1, n - 1)] - p[(size_t)std::max(j - 1, 0)]), u{0, 0, 1}, w = cross(d, u); for (int s = 0; s < 3; s++) { const double t = 2 * M_PI * s / 3 + .5; const P3 e = u * std::cos(t) + w * std::sin(t); m.put(p[(size_t)j] + e * r, e, q); } }
  for (int j = 0; j + 1 < n; j++) for (int s = 0; s < 3; s++) { const uint32_t a = b + j * 3 + s, c = b + j * 3 + (s + 1) % 3; m.i.insert(m.i.end(), {a, c, c + 3, a, c + 3, a + 3}); } }
/** San Francisco's bed: two rails between four corner posts, two standards a side which both forms have, and only in the full form bars between them (bedBars: a mesh of their own, which sinks away before the forms change) */
inline void bedSides(Piece& m, const std::function<void()>& side) { for (int s = 0; s < 4; s++) { const size_t k0 = m.v.size(); side(); m.turn(k0, s * M_PI / 2); } }
inline void bedIron(Piece& m, bool near, Mat p) {
  const double H = BED_HALF, r = near ? BED_RAIL + .003 : BED_RAIL_FAR + .003, hy = near ? BED_RAIL + 0. : BED_RAIL_FAR + 0., hz = near ? .013 : .010, b = near ? BED_BAR + 0. : BED_RAIL_FAR * .8;
  bedSides(m, [&] { stand(m, H, H, -.12, BED_TOP + .045, r, p); for (double y : {BED_FOOT + 0., BED_TOP + 0.}) { const size_t k = m.v.size(); lie(m, H - r, y, 0, hy, hz, p); for (size_t i = k; i < m.v.size(); i++) m.v[i].p[2] += (float)H; } for (double x : {-.26, .26}) prism(m, {x, 0, H}, -.12, BED_TOP - hy, b * 1.414, 4, p, -1, M_PI / 4); });
}
inline Piece bedBars() { Piece m(true); const Mat p = m.look(TINT_IRON); bedSides(m, [&] { for (double x : {-.606, -.433, -.087, .087, .433, .606}) prism(m, {x, 0, BED_HALF + 0.}, BED_FOOT + BED_RAIL, BED_TOP - BED_RAIL, BED_BAR * 1.1, 3, p); }); return m; }
/** Paris's bed: two low iron arches a side, one before the other */
inline void bedArcs(Piece& m, bool near, Mat p) {
  bedSides(m, [&] { for (int k = 0; k < 2; k++) { const double x = k ? .33 : -.33, w = .40, z = BED_HALF + (k ? .013 : -.013); std::vector<P3> q{{x - w, -.12, z}}; for (int j = 0; j <= 4; j++) { const double a = M_PI * j / 4; q.push_back({x - w * std::cos(a), .16 + .24 * std::sin(a), z}); } q.push_back({x + w, -.12, z});
    if (near) wire(m, q, BED_ARC * 1.15, p); else for (size_t j = 1; j < q.size(); j++) { const auto way = [&](size_t i) { return unit(cross(q[std::min(i + 1, q.size() - 1)] - q[i ? i - 1 : 0], {0, 0, 1})) * (double)BED_ARC_FAR; }; const P3 u = way(j - 1), v = way(j); m.face(q[j - 1] - u, q[j] - v, q[j] + v, q[j - 1] + u, {0, 0, 1}, p); } } });
}
/** the park rails and garden fences from afar where no filter smooths an edge (phones, quality.h fencePlain): both rails and five broad flat bars a panel instead of the shader's field; false: this part has none */
inline bool plain(Piece& m, int part) {
  const Mat p = m.look(TINT_IRON), st = m.look(STONE, .50, .48, .43); const auto fill = [&](double hx, int n, double lo, double hi, double top) { for (double y : {lo, hi}) lie(m, hx, y, 0, PLAIN_RAIL, .014, p); for (int k = 0; k < n; k++) { const double x = -hx + (k + .5) * 2 * hx / n; for (const auto& s : {std::pair<double, double>{lo + PLAIN_RAIL, hi - PLAIN_RAIL}, {hi + PLAIN_RAIL, top}}) if (s.second > s.first + .02) m.face({x - PLAIN_BAR, s.first, 0}, {x + PLAIN_BAR, s.first, 0}, {x + PLAIN_BAR, s.second, 0}, {x - PLAIN_BAR, s.second, 0}, {0, 0, 1}, p); } };
  switch (part) { case SPEAR: lie(m, 1, 0, 0, .28, .15, st); fill(1, 5, .40, 1.52, 1.78); return true; case SQUARE: fill(1, 5, .14, 1.10, 0); return true; case AREA: fill(1, 5, .12, .92, 1.02); return true; case AREA_GATE: for (double x : {-.44, .44}) stand(m, x, 0, .04, .98, .020, p); fill(.42, 2, .12, .92, 1.02); return true; }
  return false;
}
inline Piece build(int part, bool near) {
  Piece m(near); const Mat p = m.look(TINT_IRON), st = m.look(STONE, .50, .48, .43), gal = m.look(GALV, .55, .56, .56), wood = m.look(TINT);
  switch (part) {
    case SPEAR: lie(m, 1, 0, 0, .28, .15, st); if (near) { lie(m, 1, .40, 0, .018, .018, p); lie(m, 1, 1.52, 0, .018, .018, p); bars(m, 14, 1, .27, 1.67, .010, p, .13); } else field(m, 1, .27, 1.80, F_SPEAR); break;
    case SPEAR_POST: stand(m, 0, 0, -.30, .31, .19, st); stand(m, 0, 0, .31, 1.74, .035, p); if (near) { prism(m, {0, 0, 0}, 1.74, 1.82, .025, 5, p, .055); prism(m, {0, 0, 0}, 1.82, 1.95, .055, 5, p, 0); } break;
    case SQUARE: if (near) { for (double y : {.14, 1.02, 1.16}) lie(m, 1, y, 0, .015, .014, p); bars(m, 14, 1, -.05, 1.16, .0085, p, 0); field(m, 1, 1.03, 1.15, F_RINGS); } else field(m, 1, 0, 1.18, F_SQUARE); break;
    case SQUARE_POST: stand(m, 0, 0, -.30, 1.24, .024, p); if (near) prism(m, {0, 0, 0}, 1.24, 1.31, .036, 5, p, 0); break;
    case HOOPS: for (int k = 0; k < 4; k++) { const double x = -.75 + k * .5, w = .32, z = .012 * (k % 2 ? 1 : -1); std::vector<P3> q{{x - w, -.25, z}}; const int n = near ? 4 : 2; for (int j = 0; j <= n; j++) { const double a = M_PI * j / n; q.push_back({x - w * std::cos(a), .16 + (.25 + .006 * odd(k)) * std::sin(a), z}); } q.push_back({x + w, -.25, z}); if (near) wire(m, q, .010, p); else for (size_t j = 1; j < q.size(); j++) { const P3 a = q[j - 1], b = q[j], u = unit(cross(b - a, {0, 0, 1})) * .010; m.face(a - u, b - u, b + u, a + u, {0, 0, 1}, p); } } break;
    case AREA: if (near) { lie(m, 1, .12, 0, .018, .014, p); lie(m, 1, .92, 0, .018, .020, p); bars(m, 14, 1, -.2, .93, .009, p, .10); } else field(m, 1, 0, 1.03, F_AREA); break;
    case AREA_POST: stand(m, 0, 0, -.3, 1.10, .03, p); if (near) { prism(m, {0, 0, 0}, 1.10, 1.16, .02, 5, p, .045); prism(m, {0, 0, 0}, 1.16, 1.24, .045, 5, p, 0); } break;
    case AREA_GATE: for (double x : {-.44, .44}) stand(m, x, 0, .04, .98, .016, p); if (near) { for (double y : {.12, .92}) lie(m, .424, y, 0, .018, .014, p); bars(m, 6, .43, .12, .93, .009, p, .10); stand(m, .40, .02, .55, .65, .02, p); } else field(m, .43, .06, 1.03, F_AREA); break;
    case PICKET: for (double y : {.28, .80}) lie(m, 1, y, -.022, .040, .018, wood); for (int k = 0; k < (near ? 14 : 7); k++) { const double w = near ? .036 : .055, x = near ? -1 + (k + .5) / 7 : -1 + (k + .5) * 2 / 7, h = 1.02 + .012 * odd(k), y0 = .03; for (double z : {.010, -.010}) { if (!near && z < 0) continue; const P3 n{0, 0, z > 0 ? 1. : -1.}; m.face({x - w, y0, z}, {x + w, y0, z}, {x + w, h, z}, {x - w, h, z}, n, wood); const uint32_t i = (uint32_t)m.v.size(); m.put({x - w, h, z}, n, wood); m.put({x + w, h, z}, n, wood); m.put({x, h + .05, z}, n, wood); m.i.insert(m.i.end(), {i, i + 1, i + 2}); }
        if (near) m.face({x + w, y0, -.01}, {x + w, y0, .01}, {x + w, h, .01}, {x + w, h, -.01}, {1, 0, 0}, wood); } break;
    case PICKET_POST: stand(m, 0, -.09, -.3, 1.12, .045, wood); if (near) prism(m, {0, 0, -.09}, 1.12, 1.18, .08, 4, wood, 0, M_PI / 4); break;
    case BOARDS: if (near) { for (double y : {.3, 1.0, 1.6}) lie(m, 1, y, -.04, .045, .02, wood); for (int k = 0; k < 14; k++) { const double x = -1 + (k + .5) / 7, z = .003 * odd(k + 9), w = .069, h = 1.78 + .008 * odd(k); for (double s : {.01, -.01}) m.face({x - w, -.3, z + s}, {x + w, -.3, z + s}, {x + w, h, z + s}, {x - w, h, z + s}, {0, 0, s > 0 ? 1. : -1.}, wood); } } else lie(m, 1, .74, 0, 1.04, .01, wood); lie(m, 1, 1.80, -.01, .016, .05, wood); stand(m, -1, -.09, -.3, 1.79, .045, wood); break;
    case CHAIN: lie(m, 1, 2.36, 0, .020, .020, gal); field(m, 1, .05, 2.35, F_CHAIN); break;
    case CHAIN_POST: prism(m, {0, 0, 0}, -.3, 2.40, .03, near ? 8 : 3, gal); prism(m, {0, 0, 0}, 2.40, 2.46, .038, near ? 8 : 3, gal, 0); break;
    case RAIL: for (double y : {.52, 1.02}) { std::vector<P3> q{{-1, y, 0}, {0, y - .006, 0}, {1, y, 0}}; wire(m, q, .026, gal); } break;
    case BED_IRON: bedIron(m, near, p); break; case BED_ARCS: bedArcs(m, near, p); break;
    case RAIL_POST: prism(m, {0, 0, 0}, -.3, 1.05, .028, near ? 8 : 3, gal); break;
  }
  return m;
}
}  // namespace fence
}  // namespace geo
