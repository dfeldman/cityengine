// landmarks/paris/museums/opera-bastille.ts — the Opera Bastille (Carlos Ott, 1989): the curved colonnade/panel/glass front of the foyers, the crown and
// glass boxes, the fly tower, the terraces, the granite arch and its stair, the halls and annex, the Rue de Lyon side and the round corner.
// Line-by-line; `// opera-bastille.ts:N`. Drawn in its own east/north/height frame (paris_museums_enframe.hpp: registerRing + tools); the TS destructures
// {poly, prism, wall, beam} out of the tools, here they are `T.poly` ... . Everything is in metres east and north of the outline's centroid.
#pragma once
#include "paris_museums_enframe.hpp"

namespace geo {
namespace opera_bastille_ts {
using namespace enframe;

// :28 OSM's outline at 1.5 m, anticlockwise: only its hull matters to the registration
inline const std::vector<EN> RING = {
    {11.4, 87.5}, {13.5, 89.3}, {8.0, 94.6}, {-6.6, 101.8}, {-20.5, 102.9}, {-31.8, 100.2},
    {-35.5, 113.2}, {-36.5, 111.6}, {-40.2, 120.4}, {-50.4, 105.3}, {-45.7, 99.1}, {-47.2, 97.3},
    {-45.0, 98.1}, {-42.0, 94.1}, {-53.9, 78.7}, {-57.4, 61.5}, {-27.6, -43.1}, {-24.8, -42.4},
    {-28.2, -30.3}, {-15.1, -25.2}, {-12.9, -29.2}, {-19.2, -32.7}, {-15.9, -38.7}, {-22.4, -49.6},
    {-23.0, -59.8}, {-20.4, -69.2}, {-19.0, -68.5}, {-13.9, -78.7}, {-6.4, -84.0}, {3.2, -86.9},
    {10.6, -85.4}, {14.1, -91.4}, {20.3, -87.9}, {21.6, -90.1}, {9.1, -97.6}, {9.7, -99.8},
    {-1.6, -103.6}, {0.2, -105.8}, {-8.9, -108.4}, {-5.8, -108.1}, {14.2, -178.4}, {35.7, -172.1},
    {24.3, -130.1}, {29.8, -124.5}, {40.0, -103.0}, {35.2, -85.8}, {74.3, -8.3}, {72.3, -4.6},
    {75.7, 4.8}, {71.6, 14.7}, {59.6, 18.3}, {55.7, 25.6}, {60.5, 28.3}, {57.5, 27.5},
    {56.7, 31.6}, {30.8, 63.6}, {18.9, 82.5}, {16.3, 80.9}};

// :38 the pale cladding (the photograph: a light grey, ~200 in the sun, the city's sun takes 0.74 to pure white), the glass, the granite, the rest
constexpr Rgb PALE = {0.60, 0.60, 0.59};
constexpr Rgb PALE_DARK = {0.50, 0.50, 0.49};
constexpr Rgb PANEL = {0.66, 0.67, 0.67};  // :41 the drum's front panels, which face the afternoon sun over the Place: the city's sun gains ~2.3x there, so 0.6 is pure white
// :43 the panel grid (the photograph: ~1.8 m squares with dark joints) and the joints' width
constexpr double PANEL_CELL = 1.8, JOINT = 0.09;
constexpr Rgb JOINT_COL = {0.38, 0.39, 0.40};
constexpr Rgb ROOF = {0.55, 0.55, 0.53};
constexpr Rgb GLASS = {0.38, 0.44, 0.50};       // :46 the band and the boxes: sky in a square grid, pane by pane
constexpr Rgb GLASS_DARK = {0.14, 0.17, 0.21};  // the colonnade's recess, the lobby, the arch's screen
constexpr Rgb MULLION = {0.30, 0.33, 0.37};
constexpr Rgb GRANITE = {0.36, 0.38, 0.41};  // Lanhelin: dark blue-grey, short of black (owner, 2026-10-31)
constexpr Rgb STEP = {0.46, 0.46, 0.45};

// :53 the drum: OSM's arc
constexpr EN C = {-16.2, 62.1};
constexpr double R = 41.1;
constexpr double B0 = 269, B1 = 356;  // the glazed rim's bearings; the terraces beyond 356 deg
constexpr EN TAIL = {-51.6, 41.5};    // where the straight Rue de Lyon tail of the rim ends and the terraces begin
// :60 heights (lidar less 1 m). The panel wall's top by bearing on the arc, the stairstep across the front (the photograph): [from bearing, top] high to
// low; by the arch it runs to the rim, then steps down bay by bay toward the Rue de Lyon. Tune here.
inline const std::vector<std::array<double, 2>> PANEL_STEPS = {{{322, 31}, {312, 27}, {302, 23}, {292, 19}, {282, 15.5}, {0, 12.5}}};
// :61
inline double panelTop(double b) {
  for (const auto& s : PANEL_STEPS) if (b >= s[0]) return s[1];
  return PANEL_STEPS.back()[1];  // the TS's find() would be undefined (a throw) for a NaN bearing
}
// :63 how far the panel wall stands proud of the glass, so the steps read
constexpr double PROUD = 0.6;
// :65 the Rue de Lyon side's skin: arcade height, bay, the panelled parapet over the glass, the skin's offset off the prism
constexpr double SIDE_ARCADE = 8.5, SIDE_BAY = 6.5, SIDE_PARAPET = 2.5, SKIN = 0.05;
// :67 the side's floor bands across the glass (Street View: pale strips every storey), the roof pergola's beams, the white tower
constexpr double SIDE_FLOOR = 3.3, PERGOLA_STEP = 3.2, PERGOLA_IN = 7, PERGOLA_OUT = 1.2, TOWER_W = 9, TOWER_D = 7, TOWER_H = 42;
// :69 the round south-west corner: circle fitted to OSM's ring (0.1 m), bearings, heights
constexpr EN ROUND_C = {7.5, -56.5};
constexpr double ROUND_R = 30.7, ROUND_B0 = 188, ROUND_B1 = 283;
constexpr double ROUND_TOP = 27.5, ROUND_CAP = 3.5, ROUND_GROUND = 6;
constexpr double COLONNADE = 9, PANEL_TOP = 19, RIM = 31, CROWN = 37.5, TOWER = 47, BOX = 34.5, ARCH = 19;

inline std::vector<V3> vv(const std::array<V3, 4>& a) { return std::vector<V3>(a.begin(), a.end()); }

// :73
inline void operaBastille(MeshBuilder& out, const Fit& fit) {
  const Frame F = registerRing(RING, fit);
  Tools T = tools(out, F);
  // :77
  auto at = [&](double b, double r = R) -> EN { return {C[0] + r * jsSin((b * M_PI) / 180), C[1] + r * jsCos((b * M_PI) / 180)}; };
  // :79 thin dark joints a few cm proud of a panelled face, on the panel grid
  auto joints = [&](const EN& a, const EN& b, const EN& nrm, double l, double h0, double h1) {
    const double o = 0.04;
    const EN u = {(b[0] - a[0]) / l, (b[1] - a[1]) / l};
    auto q = [&](double e, double n, double h) -> V3 { return {e + nrm[0] * o, n + nrm[1] * o, h}; };
    for (double h = h0 + PANEL_CELL; h < h1 - 0.2; h += PANEL_CELL) T.poly({q(a[0], a[1], h), q(b[0], b[1], h), q(b[0], b[1], h + JOINT), q(a[0], a[1], h + JOINT)}, JOINT_COL, {nrm[0], nrm[1], 0});
    for (double s = PANEL_CELL / 2; s < l; s += PANEL_CELL) {
      const double e = a[0] + u[0] * s, n = a[1] + u[1] * s, w = JOINT / 2;
      T.poly({q(e - u[0] * w, n - u[1] * w, h0), q(e + u[0] * w, n + u[1] * w, h0), q(e + u[0] * w, n + u[1] * w, h1), q(e - u[0] * w, n - u[1] * w, h1)}, JOINT_COL, {nrm[0], nrm[1], 0});
    }
  };
  // :88
  auto bearingOf = [&](const EN& p) -> double { return std::fmod((jsAtan2(p[0] - C[0], p[1] - C[1]) * 180) / M_PI + 360, 360); };

  // ================================================================ the drum's rim: colonnade, panels, glass band (:90)
  // the outer face: the straight tail then the arc in 3 deg steps, as a run of edges
  std::vector<EN> OUTER = {TAIL, at(B0)};
  { const auto a = arc(C, R, B0, B1, 29); OUTER.insert(OUTER.end(), a.begin() + 1, a.end()); }
  std::vector<EN> INNER = {EN{TAIL[0] + 8, TAIL[1]}, at(B0, R - 8)};
  { const auto a = arc(C, R - 8, B0, B1, 29); INNER.insert(INNER.end(), a.begin() + 1, a.end()); }
  // the body of the rim from the colonnade's ceiling to its top, plain, and its roof terrace: drawn as a band whose "outer" path is the INNER arc, so
  // that the outer face is left to the skin below and does not fight it
  T.band(INNER, OUTER, COLONNADE, RIM, PALE, ROOF);
  // the colonnade: the recessed glazing 2.5 m behind the face, the soffit over it, and the pillars on the face
  const double RECESS = 2.5;
  for (size_t i = 0; i + 1 < OUTER.size(); i++) {
    const EN a = OUTER[i], b = OUTER[i + 1];
    const double l = jsHypot({b[0] - a[0], b[1] - a[1]});
    // outward: the run goes CLOCKWISE round the building (bearings rising from 269 to 356), so outward is LEFT of travel
    const EN nrm = {-(b[1] - a[1]) / l, (b[0] - a[0]) / l};
    const EN a2 = {a[0] - nrm[0] * RECESS, a[1] - nrm[1] * RECESS}, b2 = {b[0] - nrm[0] * RECESS, b[1] - nrm[1] * RECESS};
    // the entrance lobby right of the arch (the photograph: a tall dark glazed bay on two great pillars, under the band): the recess runs up to the band
    // there, the panel wall left out
    const double bA = bearingOf(a);
    const bool lobby = a[1] > 60 && bA > 303 && bA < 318;
    const double recessTop = lobby ? PANEL_TOP : COLONNADE;
    T.wall(b2, a2, 0, recessTop, GLASS_DARK);  // reversed: `wall` takes outward as right of travel
    T.poly({{a[0], a[1], recessTop}, {b[0], b[1], recessTop}, {b2[0], b2[1], recessTop}, {a2[0], a2[1], recessTop}}, PALE_DARK, {0, 0, -1});
    // the mezzanine's pale band across the glazing
    T.poly({{a2[0], a2[1], 4.4}, {b2[0], b2[1], 4.4}, {b2[0], b2[1], 5.0}, {a2[0], a2[1], 5.0}}, PALE, {nrm[0], nrm[1], 0});
    // the panel wall and the glass band above. The photograph's key line: the panel wall's top STEPS DOWN across the front, full height by the arch, lower
    // bay by bay toward the Rue de Lyon, the glass filling in above each step. The panels stand PROUD of the glass, so every step shows its edge.
    const double pt = a[1] < 60 ? PANEL_STEPS.back()[1] : panelTop(bA);
    const double p0 = lobby ? PANEL_TOP : COLONNADE;
    const EN pa = {a[0] + nrm[0] * PROUD, a[1] + nrm[1] * PROUD}, pb = {b[0] + nrm[0] * PROUD, b[1] + nrm[1] * PROUD};
    if (pt > p0) {
      T.mottled({{{pa[0], pa[1], p0}, {pb[0], pb[1], p0}, {pb[0], pb[1], pt}, {pa[0], pa[1], pt}}}, PANEL, {nrm[0], nrm[1], 0}, PANEL_CELL, 0.03);
      joints(pa, pb, nrm, l, p0, pt);
      T.poly({{a[0], a[1], pt}, {b[0], b[1], pt}, {pb[0], pb[1], pt}, {pa[0], pa[1], pt}}, PALE, {0, 0, 1});         // the step's top
      T.poly({{a[0], a[1], p0}, {b[0], b[1], p0}, {pb[0], pb[1], p0}, {pa[0], pa[1], p0}}, PALE_DARK, {0, 0, -1});  // its soffit
      // the step's ends, where the next bay's panel top differs
      const double oa = i > 0 ? (OUTER[i - 1][1] < 60 ? PANEL_STEPS.back()[1] : panelTop(bearingOf(OUTER[i - 1]))) : p0;
      const double ob = i + 2 < OUTER.size() ? (b[1] < 60 ? PANEL_STEPS.back()[1] : panelTop(bearingOf(b))) : p0;
      if (oa < pt - 0.1) T.poly({{a[0], a[1], jsMax(oa, p0)}, {pa[0], pa[1], jsMax(oa, p0)}, {pa[0], pa[1], pt}, {a[0], a[1], pt}}, PANEL, {-(b[0] - a[0]), -(b[1] - a[1]), 0});
      if (ob < pt - 0.1) T.poly({{b[0], b[1], jsMax(ob, p0)}, {pb[0], pb[1], jsMax(ob, p0)}, {pb[0], pb[1], pt}, {b[0], b[1], pt}}, PANEL, {(b[0] - a[0]), (b[1] - a[1]), -0.0});
    }
    if (pt < RIM - 0.1) {
      const double g0 = pt;
      T.mottled({{{a[0], a[1], g0}, {b[0], b[1], g0}, {b[0], b[1], RIM}, {a[0], a[1], RIM}}}, GLASS, {nrm[0], nrm[1], 0}, 1.6, 0.06);
      for (double h = g0; h < RIM - 0.1; h += 1.6) {
        const double o = 0.22;
        T.poly({{a[0] + nrm[0] * o, a[1] + nrm[1] * o, h}, {b[0] + nrm[0] * o, b[1] + nrm[1] * o, h}, {b[0] + nrm[0] * o, b[1] + nrm[1] * o, h + 0.15}, {a[0] + nrm[0] * o, a[1] + nrm[1] * o, h + 0.15}}, MULLION, {nrm[0], nrm[1], 0});
      }
      for (double s = 0.8; s < l; s += 1.6) {
        const double t = s / l, e = a[0] + (b[0] - a[0]) * t, n = a[1] + (b[1] - a[1]) * t;
        const EN u = {(b[0] - a[0]) / l, (b[1] - a[1]) / l};
        T.poly({{e - u[0] * 0.08 + nrm[0] * 0.22, n - u[1] * 0.08 + nrm[1] * 0.22, g0}, {e + u[0] * 0.08 + nrm[0] * 0.22, n + u[1] * 0.08 + nrm[1] * 0.22, g0},
                {e + u[0] * 0.08 + nrm[0] * 0.22, n + u[1] * 0.08 + nrm[1] * 0.22, RIM}, {e - u[0] * 0.08 + nrm[0] * 0.22, n - u[1] * 0.08 + nrm[1] * 0.22, RIM}}, MULLION, {nrm[0], nrm[1], 0});
      }
    }
    // the pillars: square, 1.4 m, at every third vertex of the run (6.5 m), from the street to the colonnade's ceiling
    const EN u = {(b[0] - a[0]) / l, (b[1] - a[1]) / l};
    auto pillar = [&](const EN& c, double h, double w = 0.7) {
      T.prism({{c[0] - u[0] * w, c[1] - u[1] * w}, {c[0] + u[0] * w, c[1] + u[1] * w}, {c[0] + u[0] * w - nrm[0] * 2 * w, c[1] + u[1] * w - nrm[1] * 2 * w},
               {c[0] - u[0] * w - nrm[0] * 2 * w, c[1] - u[1] * w - nrm[1] * 2 * w}}, 0, h, PALE, std::nullopt);
    };
    // the lobby's two great pillars at its ends, the colonnade's at every third vertex elsewhere
    const double bB = bearingOf(b);
    if (lobby && (i == 0 || bearingOf(OUTER[i - 1]) <= 303)) pillar(a, PANEL_TOP, 1.2);
    else if (lobby && (bB >= 318 || OUTER[i + 1][1] <= 60)) pillar(b, PANEL_TOP, 1.2);
    else if (i % 3 == 0 && !lobby) pillar(a, COLONNADE);
    if (i + 2 == OUTER.size()) pillar(b, COLONNADE);
  }
  // the parapet along the rim's top, and the crown set back behind it (:156)
  std::vector<EN> CROWN_RING = arc(C, R - 8.5, B0, B1, 29);
  for (const EN& e : std::vector<EN>{{-12, 94}, {-4, 86}, {2, 74}, {8, 64}, {16, 54}, {22, 40}, {26, 24}, {26, -8}, {26, -26}, {-22, -26}, {-36, -8}, {-38, 20}, {-40, 40}, {-43.5, 52}})
    CROWN_RING.push_back(e);
  T.prism(CROWN_RING, RIM - 0.5, CROWN, PALE, ROOF, 3, 0.015);
  // the glass boxes on the rim's north end, behind and above the arch (the photograph's stacked greenhouses)
  static const double BOXES[3][4] = {{-46, -37, 82, 91}, {-39, -29, 88, 98}, {-30, -22, 93, 101}};
  for (const auto& bx : BOXES) {
    const double x0 = bx[0], x1 = bx[1], n0 = bx[2], n1 = bx[3];
    T.prism({{x0, n0}, {x1, n0}, {x1, n1}, {x0, n1}}, RIM, BOX, GLASS, tone(GLASS, 1.08), 1.6, 0.06);
    for (double h : {RIM + 1.2, RIM + 2.4}) {
      T.beam({x0 - 0.1, n0 - 0.1, h}, {x1 + 0.1, n0 - 0.1, h}, 0.08, MULLION);
      T.beam({x0 - 0.1, n1 + 0.1, h}, {x1 + 0.1, n1 + 0.1, h}, 0.08, MULLION);
      T.beam({x0 - 0.1, n0 - 0.1, h}, {x0 - 0.1, n1 + 0.1, h}, 0.08, MULLION);
      T.beam({x1 + 0.1, n0 - 0.1, h}, {x1 + 0.1, n1 + 0.1, h}, 0.08, MULLION);
    }
  }

  // ================================================================ the fly tower and its stepped shoulder (:170)
  T.prism({{-24, 20}, {18, 20}, {18, 50}, {8, 50}, {8, 62}, {-24, 62}}, CROWN - 0.5, TOWER, PALE, ROOF, 3, 0.015);
  // the steps down its west side (the photograph's staircase silhouette right of the tower)
  T.prism({{-30, 36}, {-24, 36}, {-24, 60}, {-30, 60}}, CROWN - 0.5, 44.5, PALE, ROOF, 3, 0.015);
  T.prism({{-36, 40}, {-30, 40}, {-30, 60}, {-36, 60}}, CROWN - 0.5, 41.5, PALE, ROOF, 3, 0.015);
  T.prism({{-42, 42}, {-36, 42}, {-36, 58}, {-42, 58}}, CROWN - 0.5, 39.5, PALE, ROOF, 3, 0.015);
  // the 41-45 m block north of the tower's foot
  T.prism({{-12, 62}, {8, 62}, {8, 68}, {-12, 68}}, CROWN - 0.5, 41, PALE, ROOF, 3, 0.015);

  // ================================================================ the terraces (:179)
  // north-east: bands parallel to the edge from the rim's end round to the Rue de Charenton, stepping down to it
  std::vector<EN> NE_PATH = arc(C, R, B1, 397, 8);  // 356 deg on round to 37 deg
  NE_PATH.push_back({18.9, 82.5});
  NE_PATH.push_back({30.8, 63.6});
  // the path runs clockwise round the building (east along the north side), so inward is to its RIGHT: offset negative
  static const double NE[4][3] = {{0, 4.5, 17}, {4.5, 9, 21}, {9, 13.5, 25}, {13.5, 18, 29}};
  for (const auto& ne : NE) T.band(offsetPath(NE_PATH, -ne[0]), offsetPath(NE_PATH, -ne[1]), 0, ne[2], PALE, ROOF, 3, 0.015);
  // west, along the Rue de Lyon: the edge from the rim's tail to the jog at N -30, bands stepping up into the crown
  const EN W0 = {-51.3, 40}, W1 = {-31.4, -30};
  const double wl = jsHypot({W1[0] - W0[0], W1[1] - W0[1]});
  const EN wn = {(W1[1] - W0[1]) / wl, -(W1[0] - W0[0]) / wl};  // right of travel southward: outward (west)
  static const double W[4][3] = {{0, 7, 25}, {7, 10, 29}, {10, 14, 33}, {14, 21, 37}};
  for (const auto& w : W) {
    const double d0 = w[0], d1 = w[1], h = w[2];
    T.band({{W0[0] - wn[0] * d0, W0[1] - wn[1] * d0}, {W1[0] - wn[0] * d0, W1[1] - wn[1] * d0}}, {{W0[0] - wn[0] * d1, W0[1] - wn[1] * d1}, {W1[0] - wn[0] * d1, W1[1] - wn[1] * d1}}, 0, h, PALE, ROOF, 3, 0.015);
  }
  // the end wall closing the rim's tail over the first terrace
  T.wall({TAIL[0] + 8, TAIL[1]}, TAIL, COLONNADE, RIM, PALE);

  // ================================================================ the arch and its stair (:196)
  // the frame stands proud of the drum at bearing 331 from its centre, facing 302 to the Place; its own frame: u along the front (bearing 32), v out toward
  // the Place, h up
  const EN A = {-39, 103};
  const EN U = {jsSin((32 * M_PI) / 180), jsCos((32 * M_PI) / 180)};
  const EN Vv = {jsSin((302 * M_PI) / 180), jsCos((302 * M_PI) / 180)};
  auto ap = [&](double u, double v) -> EN { return {A[0] + U[0] * u + Vv[0] * v, A[1] + U[1] * u + Vv[1] * v}; };
  // :203 `top` omitted = the colour (the TS default `top = colour`)
  auto abox = [&](double u0, double u1, double v0, double v1, double h0, double h1, const Rgb& colour, const std::optional<Rgb>& top = std::nullopt) {
    T.prism({ap(u0, v0), ap(u1, v0), ap(u1, v1), ap(u0, v1)}, h0, h1, colour, top ? top : std::optional<Rgb>(colour));
  };
  const double FLOOR = 3.4;  // the stair's top: the lidar's ground steps up 3-4 m to the arch
  const double W2 = 10, D = 2.2;
  // the platform the frame stands on, back to the drum
  abox(-12, 12, -9, 1.2, 0, FLOOR, GRANITE);
  // the posts and the lintel
  abox(-W2, -W2 + D, -D / 2, D / 2, FLOOR, FLOOR + ARCH, GRANITE);
  abox(W2 - D, W2, -D / 2, D / 2, FLOOR, FLOOR + ARCH, GRANITE);
  abox(-W2, W2, -D / 2, D / 2, FLOOR + ARCH - D, FLOOR + ARCH, GRANITE);
  // the dark screen inside the frame, set back half a metre, with its grid of thin granite mullions
  abox(-W2 + D, W2 - D, -D / 2 - 0.6, -D / 2 - 0.4, FLOOR, FLOOR + ARCH - D, GLASS_DARK);
  for (int k = 1; k < 6; k++) abox(-W2 + D + ((2 * W2 - 2 * D) * k) / 6 - 0.1, -W2 + D + ((2 * W2 - 2 * D) * k) / 6 + 0.1, -D / 2 - 0.4, -D / 2 - 0.2, FLOOR, FLOOR + ARCH - D, GRANITE);
  for (int k = 1; k < 7; k++) abox(-W2 + D, W2 - D, -D / 2 - 0.4, -D / 2 - 0.2, FLOOR + ((ARCH - D) * k) / 7 - 0.1, FLOOR + ((ARCH - D) * k) / 7 + 0.1, GRANITE);
  // the glazed hall between the frame and the drum's wall
  abox(-W2 + 0.5, W2 - 0.5, -9, -D / 2 - 0.7, FLOOR, FLOOR + ARCH - 1.5, GLASS_DARK, tone(GLASS_DARK, 1.2));
  // the stair: seventeen risers of 0.2 m over 13.6 m, the full width of the frame and a little more
  for (int k = 0; k < 17; k++) abox(-12, 12, 1.2 + k * 0.8, 1.2 + (k + 1) * 0.8, 0, FLOOR - 0.2 * (k + 1) + 0.2, STEP, tone(STEP, 1.03));
  // the stair's side walls, granite
  for (double s : {-1.0, 1.0}) abox(s * 12, s * 12.6, 1.2, 14.8, 0, FLOOR + 0.6, GRANITE);

  // ================================================================ the halls behind, and the annex: plain prisms (:224)
  struct Rear { std::vector<EN> ring; double h; };
  const std::vector<Rear> rear = {
      {{{12, 36}, {36, 36}, {48, 0}, {44, -10}, {12, -10}}, 37.5},  // the east halls
      {{{30.8, 63.6}, {56.7, 31.6}, {48, 24}, {24, 52}}, 21.5},     // along the Rue de Charenton
      {{{56.7, 31.6}, {71.6, 14.7}, {75.7, 4.8}, {74.3, -8.3}, {60, -6}, {46, 22}}, 18.5},
      {{{60, -6}, {74.3, -8.3}, {35.2, -85.8}, {28, -68}, {44, -36}}, 18.5},
      {{{28, -34}, {44, -36}, {40, -66}, {28, -68}}, 17.5},
      {{{-2, -30}, {28, -34}, {28, -68}, {14, -72}, {0, -68}}, 41.5},  // the rear stage
      {{{-13, -29}, {-4, -44}, {12, -73}, {20, -88}, {14, -91}, {5, -76}, {-10, -49}, {-19, -33}}, 36},
      {{{-21, -44}, {-10, -49}, {5, -76}, {8, -82}, {-6, -84}, {-14, -78}, {-23, -60}}, 27},
      {{{29, -63}, {35, -86}, {33, -104}, {15, -71}}, 26.5},
      {{{16, -86}, {24, -88}, {26, -108}, {18, -106}}, 32.5},
      {{{-6, -108}, {14, -178}, {36, -172}, {24, -130}, {30, -124}, {22, -100}, {10, -100}}, 28.5},  // the annex down the Rue de Lyon
  };
  for (const Rear& r : rear) T.prism(r.ring, 0, r.h, PALE, ROOF);

  // ================================================================ the Rue de Lyon side (the photograph, right of the drum) (:240)
  // a straight face skinned like the front: an arcade of square pillars at the street over dark glazing, a glass curtain wall in the 1.6 m grid above, and a
  // panelled parapet with the joints. Outward is RIGHT of travel.
  auto side = [&](const EN& a, const EN& b, double top, bool arcade = true) {
    const double l = jsHypot({b[0] - a[0], b[1] - a[1]});
    const EN u = {(b[0] - a[0]) / l, (b[1] - a[1]) / l};
    const EN nrm = {u[1], -u[0]};
    auto at = [&](const EN& p, double o) -> EN { return {p[0] + nrm[0] * o, p[1] + nrm[1] * o}; };  // :246
    const EN A = at(a, SKIN), B = at(b, SKIN);
    auto q = [&](double h0, double h1, const Rgb& c, double cell = 0, double sp = 0.03) {
      const std::array<V3, 4> pts = {{{A[0], A[1], h0}, {B[0], B[1], h0}, {B[0], B[1], h1}, {A[0], A[1], h1}}};
      if (cell != 0 && !std::isnan(cell)) T.mottled(pts, c, {nrm[0], nrm[1], 0}, cell, sp);
      else T.poly(vv(pts), c, {nrm[0], nrm[1], 0});
    };
    auto at3 = [&](const EN& p, double o, double h) -> V3 { const EN r = at(p, o); return {r[0], r[1], h}; };
    const double g0 = arcade ? SIDE_ARCADE : 0, g1 = top - SIDE_PARAPET;
    if (arcade) {
      q(0, SIDE_ARCADE, GLASS_DARK);
      for (double s = SIDE_BAY / 2; s < l; s += SIDE_BAY) {
        const EN c = {a[0] + u[0] * s, a[1] + u[1] * s};
        const double w = 0.6;
        T.prism({{c[0] - u[0] * w, c[1] - u[1] * w}, {c[0] + u[0] * w, c[1] + u[1] * w}, at({c[0] + u[0] * w, c[1] + u[1] * w}, 1.8), at({c[0] - u[0] * w, c[1] - u[1] * w}, 1.8)}, 0, SIDE_ARCADE, PALE, std::nullopt);
      }
      // the canopy over the arcade
      T.poly({{A[0], A[1], SIDE_ARCADE}, {B[0], B[1], SIDE_ARCADE}, at3(b, 2, SIDE_ARCADE), at3(a, 2, SIDE_ARCADE)}, PALE_DARK, {0, 0, -1});
      T.poly({at3(a, 2, SIDE_ARCADE), at3(b, 2, SIDE_ARCADE), at3(b, 2, SIDE_ARCADE + 0.8), at3(a, 2, SIDE_ARCADE + 0.8)}, PALE, {nrm[0], nrm[1], 0});
    }
    if (g1 > g0 + 1) {
      q(g0, g1, GLASS, 1.6, 0.06);
      for (double h = g0 + SIDE_FLOOR; h < g1 - 0.5; h += SIDE_FLOOR) T.poly({at3(a, SKIN + 0.25, h), at3(b, SKIN + 0.25, h), at3(b, SKIN + 0.25, h + 0.7), at3(a, SKIN + 0.25, h + 0.7)}, PALE, {nrm[0], nrm[1], 0});
      for (double h = g0; h < g1; h += 1.6) T.poly({at3(a, SKIN + 0.15, h), at3(b, SKIN + 0.15, h), at3(b, SKIN + 0.15, h + 0.15), at3(a, SKIN + 0.15, h + 0.15)}, MULLION, {nrm[0], nrm[1], 0});
      for (double s = 0.8; s < l; s += 1.6) {
        const double e = a[0] + u[0] * s, n = a[1] + u[1] * s;
        T.poly({at3({e - u[0] * 0.08, n - u[1] * 0.08}, SKIN + 0.15, g0), at3({e + u[0] * 0.08, n + u[1] * 0.08}, SKIN + 0.15, g0), at3({e + u[0] * 0.08, n + u[1] * 0.08}, SKIN + 0.15, g1),
                at3({e - u[0] * 0.08, n - u[1] * 0.08}, SKIN + 0.15, g1)}, MULLION, {nrm[0], nrm[1], 0});
      }
    }
    q(jsMax(g1, g0), top, PANEL, PANEL_CELL, 0.03);
    joints(A, B, nrm, l, jsMax(g1, g0), top);
  };
  // the west terraces' street face, then the halls and the annex down the Rue de Lyon (travel southward: outward west)
  side(W0, W1, 25);
  // the pergola on the wing's roof: beams across the terrace every few metres, cantilevered over the street, on a rail
  for (double s = 2; s < wl - 1; s += PERGOLA_STEP) {
    const double e = W0[0] + ((W1[0] - W0[0]) * s) / wl, n = W0[1] + ((W1[1] - W0[1]) * s) / wl;
    T.beam({e + wn[0] * PERGOLA_OUT, n + wn[1] * PERGOLA_OUT, 26.4}, {e - wn[0] * PERGOLA_IN, n - wn[1] * PERGOLA_IN, 26.4}, 0.35, PALE);
    T.beam({e - wn[0] * (PERGOLA_IN - 0.5), n - wn[1] * (PERGOLA_IN - 0.5), 25}, {e - wn[0] * (PERGOLA_IN - 0.5), n - wn[1] * (PERGOLA_IN - 0.5), 26.4}, 0.3, PALE);
  }
  {
    const double e0 = W0[0] + ((W1[0] - W0[0]) * 2) / wl, n0 = W0[1] + ((W1[1] - W0[1]) * 2) / wl;
    const double e1 = W1[0] - ((W1[0] - W0[0]) * 1) / wl, n1 = W1[1] - ((W1[1] - W0[1]) * 1) / wl;
    T.beam({e0 - wn[0] * 1, n0 - wn[1] * 1, 26.9}, {e1 - wn[0] * 1, n1 - wn[1] * 1, 26.9}, 0.3, PALE);
  }
  // the tall white tower where the wing meets the drum (Street View: a sheer panelled slab with a glazed slot beside it)
  {
    const double t0 = 3, ux = (W1[0] - W0[0]) / wl, uy = (W1[1] - W0[1]) / wl;
    auto p = [&](double s, double d) -> EN { return {W0[0] + ux * s - wn[0] * d, W0[1] + uy * s - wn[1] * d}; };
    T.prism({p(t0, -0.5), p(t0 + TOWER_W, -0.5), p(t0 + TOWER_W, TOWER_D), p(t0, TOWER_D)}, 0, TOWER_H, PALE, ROOF, 3, 0.02);
    T.prism({p(t0 + TOWER_W, 0.5), p(t0 + TOWER_W + 3, 0.5), p(t0 + TOWER_W + 3, TOWER_D), p(t0 + TOWER_W, TOWER_D)}, 0, TOWER_H - 4, GLASS, ROOF, 1.6, 0.06);
  }
  // the round bit: the south-west corner is a true arc (OSM's ring and its columns fit a circle to 0.1 m), a glazed drum with pale floor bands under a
  // panelled top band, the columns standing free at its foot
  {
    auto at2 = [&](double b, double r) -> EN { return {ROUND_C[0] + r * jsSin((b * M_PI) / 180), ROUND_C[1] + r * jsCos((b * M_PI) / 180)}; };
    const double n = std::ceil((ROUND_B1 - ROUND_B0) / 3);
    for (double k = 0; k < n; k++) {
      const double b0 = ROUND_B0 + ((ROUND_B1 - ROUND_B0) * k) / n, b1 = ROUND_B0 + ((ROUND_B1 - ROUND_B0) * (k + 1)) / n;
      const double bm = (((b0 + b1) / 2) * M_PI) / 180;
      const V3 nrm = {jsSin(bm), jsCos(bm), 0};
      auto q = [&](double r, double h0, double h1) -> std::array<V3, 4> {
        const EN A = at2(b0, r), B = at2(b1, r);
        return {{{A[0], A[1], h0}, {B[0], B[1], h0}, {B[0], B[1], h1}, {A[0], A[1], h1}}};
      };
      const double R0 = ROUND_R + 0.05;
      T.poly(vv(q(R0 - 0.5, 0, ROUND_GROUND)), GLASS_DARK, nrm);  // the ground floor, recessed behind the columns
      T.poly(vv(q(R0, ROUND_GROUND - 0.6, ROUND_GROUND)), PALE_DARK, nrm);
      T.mottled(q(R0, ROUND_GROUND, ROUND_TOP - ROUND_CAP), GLASS, nrm, 1.6, 0.06);
      for (double h = ROUND_GROUND + SIDE_FLOOR; h < ROUND_TOP - ROUND_CAP - 0.5; h += SIDE_FLOOR) T.poly(vv(q(R0 + 0.25, h, h + 0.6)), PALE, nrm);
      for (double h = ROUND_GROUND; h < ROUND_TOP - ROUND_CAP; h += 1.6) T.poly(vv(q(R0 + 0.12, h, h + 0.12)), MULLION, nrm);
      // one vertical mullion per 3 deg segment: 1.6 m at this radius, the building's grid
      {
        const double t = (b0 * M_PI) / 180;
        const EN u = {jsCos(t), -jsSin(t)}, c = at2(b0, R0 + 0.12);
        const double w = 0.08;
        T.poly({{c[0] - u[0] * w, c[1] - u[1] * w, ROUND_GROUND}, {c[0] + u[0] * w, c[1] + u[1] * w, ROUND_GROUND}, {c[0] + u[0] * w, c[1] + u[1] * w, ROUND_TOP - ROUND_CAP},
                {c[0] - u[0] * w, c[1] - u[1] * w, ROUND_TOP - ROUND_CAP}}, MULLION, nrm);
      }

      T.mottled(q(R0, ROUND_TOP - ROUND_CAP, ROUND_TOP), PANEL, nrm, PANEL_CELL, 0.03);
      // the soffit under the ground floor's overhang
      {
        const EN A0 = at2(b0, R0 - 0.5), B0_ = at2(b1, R0 - 0.5), A1 = at2(b0, R0), B1_ = at2(b1, R0);
        T.poly({{A0[0], A0[1], ROUND_GROUND - 0.6}, {B0_[0], B0_[1], ROUND_GROUND - 0.6}, {B1_[0], B1_[1], ROUND_GROUND - 0.6}, {A1[0], A1[1], ROUND_GROUND - 0.6}}, PALE_DARK, {0, 0, -1});
      }
    }
    // the roof's lip and the columns (OSM: 0.6 m round, 6/12/18 m, the 18 m ones rising to the top band's floor)
    for (int k = 0; k <= 32; k++) {
      const double b = ROUND_B0 + ((ROUND_B1 - ROUND_B0) * k) / 32;
      if (k % 4 == 0) {
        const EN c = at2(b, ROUND_R + 1.2);
        T.prism({{c[0] - 0.5, c[1] - 0.5}, {c[0] + 0.5, c[1] - 0.5}, {c[0] + 0.5, c[1] + 0.5}, {c[0] - 0.5, c[1] + 0.5}}, 0, ROUND_GROUND - 0.6, PALE, std::nullopt);
      }
    }
  }
  side({-5.8, -108.1}, {14.2, -178.4}, 28.5);
  // the stepped white blocks above: panel grid on each step's street face, no glass (the photograph's tall white shoulders)
  for (int i = 1; i < 4; i++) {
    const double d0 = W[i][0], h = W[i][2];
    const EN a = {W0[0] - wn[0] * d0, W0[1] - wn[1] * d0}, b = {W1[0] - wn[0] * d0, W1[1] - wn[1] * d0};
    const double l = jsHypot({b[0] - a[0], b[1] - a[1]});
    const EN nrm = {(b[1] - a[1]) / l, -(b[0] - a[0]) / l};
    const double prev = W[i - 1][2];  // W[W.findIndex((w) => w[0] === d0) - 1][2]
    joints({a[0] + nrm[0] * SKIN, a[1] + nrm[1] * SKIN}, {b[0] + nrm[0] * SKIN, b[1] + nrm[1] * SKIN}, nrm, l, prev, h);
  }
}

}  // namespace opera_bastille_ts

using opera_bastille_ts::operaBastille;

}  // namespace geo
