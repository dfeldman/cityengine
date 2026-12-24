// sf_moscone_west.hpp — Moscone West at 4th and Howard (port only): three tall storeys of glass with pale floor lines, a rounded glass corner, a thin roof that reaches out over both streets,
// service walls to Minna Street and the neighbour; and the glass entrance hall of Moscone North. Called by sf_ring_tower.hpp build() and sf_yerba_buena.hpp mosconeNorth().
#pragma once
#include "sf_moscone_hall.hpp"

namespace geo {
namespace moscone_west {
using blank_wall::At; using blank_wall::block; using blank_wall::facing;
TUNE(double, MW_ROOF, 31.4);     // under side of the roof, m
TUNE(double, MW_TOP, 34.0);      // top of the plant box
TUNE(double, MW_REACH, 2.6);     // the roof over the streets
TUNE(double, MW_FIN_EVERY, 6.0);
inline const Rgb WHITE{.66, .67, .67}, STEEL{.50, .52, .53}, DARK{.17, .18, .19}, WGLASS{.15, .21, .22};

// three pairs of doors under a glass-thin canopy, the name standing on its edge
inline void entrance(MeshBuilder& out, const At& w, double u, double reach, double y, const std::string& name, double h, double wide) {
  const double METAL = surfaceTag("metal"), CONC = surfaceTag("concrete");
  if (reach > 0) block(out, w, u, y, 0, wide / 2 + .6, .14, reach / 2, WHITE, METAL);
  if (LM_LEVEL) return;
  block(out, w, u, 2.75, 0, 3.7, .14, .12, DARK, METAL);
  for (int k = -1; k <= 1; k++) for (double s : {-1.05, 0., 1.05}) block(out, w, u + k * 2.35 + s, 1.32, 0, s == 0 ? .03 : .06, 1.32, .08, DARK, METAL);
  for (int k = -1; k <= 1; k++) for (double s : {-.12, .12}) block(out, w, u + k * 2.35 + s, 1.1, .16, .018, .32, .04, moscone_hall::FRAME_LT, METAL);
  moscone_hall::flat(out, w, u - 3.5, u + 3.5, 0, 1.6, .014, true, {.10, .10, .105}, CONC);
  if (reach > 0) for (double s : {-.36, 0., .36}) moscone_hall::flat(out, w, u + s * wide - .5, u + s * wide + .5, reach * .5 - .07, reach * .5 + .07, y - .155, false, {.80, .78, .70}, METAL);
  if (!name.empty()) moscone_hall::word(out, w, name, u, y + .14 + h * .62, reach + .02, h, wide, {.92, .92, .90}, "front");
}

inline Ring hullOf(Ring p) {   // counter-clockwise
  std::sort(p.begin(), p.end(), [](const P2& a, const P2& b) { return a.x < b.x || (a.x == b.x && a.z < b.z); }); Ring h(2 * p.size() + 2); size_t k = 0;
  const auto turn = [](const P2& a, const P2& b, const P2& c) { return ((b.x - a.x) * (c.z - b.z) - (b.z - a.z) * (c.x - b.x)) / std::max(1e-9, std::hypot(b.x - a.x, b.z - a.z) * std::hypot(c.x - b.x, c.z - b.z)); };
  for (size_t i = 0; i < p.size(); i++) { while (k >= 2 && turn(h[k - 2], h[k - 1], p[i]) <= .02) k--; h[k++] = p[i]; }
  for (size_t i = p.size() - 1, t = k + 1; i-- > 0;) { while (k >= t && turn(h[k - 2], h[k - 1], p[i]) <= .02) k--; h[k++] = p[i]; }
  h.resize(k > 1 ? k - 1 : k); return h;
}

inline bool build(MeshBuilder& out, const Fit& fit) {
  if (!fit.ring || fit.ring->size() < 4) return false; Ring r = *fit.ring; double area = 0; const size_t n = r.size();
  for (size_t i = 0; i < n; i++) area += r[i].x * r[(i + 1) % n].z - r[(i + 1) % n].x * r[i].z; if (area < 0) std::reverse(r.begin(), r.end());
  if (!LM_LEVEL) LM_LEVELS = 3;
  const double METAL = surfaceTag("metal"), CONC = surfaceTag("concrete"), PANEL = surfaceTag("panel"), Y1 = 9.95, Y2 = 20.55, YR = MW_ROOF;
  std::vector<At> E; size_t minna = 0; for (size_t i = 0; i < n; i++) { const P2 a = r[i], b = r[(i + 1) % n]; const double L = std::max(1e-6, std::hypot(b.x - a.x, b.z - a.z)); E.push_back(blank_wall::along(a, b, (b.z - a.z) / L, -(b.x - a.x) / L)); if (E[i].L > E[minna].L) minna = i; }
  const double mx = E[minna].nx, mz = E[minna].nz, fx = mz, fz = -mx;   // the wall to Minna Street looks north-west; 4th Street is a quarter turn clockwise from it, Howard opposite
  const auto service = [&](double nx, double nz, double L) { return nx * mx + nz * mz > .5 || (nx * fx + nz * fz < -.7 && L > 6); };
  int howard = -1, fourth = -1;
  for (size_t i = 0; i < n; i++) { const At& w = E[i]; if (w.L < .2) continue;
    if (service(w.nx, w.nz, w.L)) { blank_wall::wall(out, w(0, 0), w(w.L, 0), w.nx, w.nz, 0, Y1, {.47, .47, .46}, blank_wall::PRECAST, w.L > 6, false); blank_wall::wall(out, w(0, 0), w(w.L, 0), w.nx, w.nz, Y1, YR, WHITE, blank_wall::PANELS, false, false);
      if (w.L > 3) for (double y : {Y1, Y2}) block(out, w, w.L / 2, y, 0, w.L / 2, .12, .04, STEEL, METAL); continue; }
    if (-(w.nx * mx + w.nz * mz) > .85 && (howard < 0 || w.L > E[(size_t)howard].L)) howard = (int)i; if (w.nx * fx + w.nz * fz > .85 && (fourth < 0 || w.L > E[(size_t)fourth].L)) fourth = (int)i;
    block(out, w, w.L / 2, -.15, 0, w.L / 2, .5, .05, DARK, CONC);
    moscone_hall::glass(out, w, 0, w.L, .35, Y1 - .25, 0, WGLASS, moscone_hall::FRAME_DK, 1.9, 3.1, true); moscone_hall::glass(out, w, 0, w.L, Y1 + .25, Y2 - .25, 0, WGLASS, moscone_hall::FRAME_DK, 1.9, 3.4, true); moscone_hall::glass(out, w, 0, w.L, Y2 + .25, YR, 0, WGLASS, moscone_hall::FRAME_DK, 1.9, 3.5, true);
    for (double y : {Y1, Y2}) block(out, w, w.L / 2, y, 0, w.L / 2, .25, .09, WHITE, METAL);
    if (LM_LEVEL < 2 && w.L > 2.5) { const int k = std::max(1, (int)std::lround(w.L / MW_FIN_EVERY)); for (int j = 0; j < k; j++) block(out, w, w.L * (j + .5) / k, (.35 + YR) / 2, 0, .06, (YR - .35) / 2, .17, WHITE, METAL); }
  }
  // the doors stand at the corner's two sides: Howard Street's wall ends there, 4th Street's begins there
  if (howard >= 0) { const At& w = E[(size_t)howard]; if (w.L > 9) entrance(out, w, w.L - std::min(9.0, w.L / 2), 3.2, 4.3, "MOSCONE WEST", .85, 11); }
  if (fourth >= 0) { const At& w = E[(size_t)fourth]; if (w.L > 9) entrance(out, w, std::min(9.0, w.L / 2), 3.2, 4.3, "MOSCONE WEST", .85, 11); }
  // the roof: one thin plate on the hull of the plan
  const Ring h = hullOf(r); const size_t m = h.size(); if (m < 3) return true; std::vector<std::array<double, 3>> line;
  for (size_t i = 0; i < m; i++) { const P2 a = h[i], b = h[(i + 1) % m]; const double L = std::hypot(b.x - a.x, b.z - a.z), nx = (b.z - a.z) / L, nz = -(b.x - a.x) / L; line.push_back({nx, nz, service(nx, nz, L) ? .35 : (double)MW_REACH}); }
  Ring o; for (size_t i = 0; i < m; i++) { const auto &p = line[(i + m - 1) % m], &q = line[i]; const double det = p[0] * q[1] - p[1] * q[0], d = p[2], g = q[2];
    if (std::fabs(det) < .08) o.push_back({h[i].x + (p[0] + q[0]) / 2 * std::max(d, g), h[i].z + (p[1] + q[1]) / 2 * std::max(d, g)}); else o.push_back({h[i].x + (d * q[1] - g * p[1]) / det, h[i].z + (g * p[0] - d * q[0]) / det}); }
  const std::array<V2, 4> Q{{{0, 0}, {1, 0}, {1, 1}, {0, 1}}};
  for (size_t i = 1; i + 1 < m; i++) out.quad({{{o[0].x, YR, o[0].z}, {o[i + 1].x, YR, o[i + 1].z}, {o[i].x, YR, o[i].z}, {o[0].x, YR, o[0].z}}}, {0, -1, 0}, Q, moscone_hall::SOFFIT, PANEL);
  for (size_t i = 0; i < m; i++) { const P2 a = o[i], b = o[(i + 1) % m]; const double L = std::max(1e-6, std::hypot(b.x - a.x, b.z - a.z)); out.quad({{{a.x, YR, a.z}, {b.x, YR, b.z}, {b.x, YR + .5, b.z}, {a.x, YR + .5, a.z}}}, {(b.z - a.z) / L, 0, -(b.x - a.x) / L}, Q, WHITE, METAL); }
  capPolygon(out, o, YR + .5, {.52, .52, .51}, CONC);
  // the plant box along Minna Street
  const At& w = E[minna]; const double u0 = w.L * .12, u1 = w.L * .88, o0 = -3, o1 = -19, T = MW_TOP;
  const P2 c[4] = {w(u0, o0), w(u1, o0), w(u1, o1), w(u0, o1)}; const double N[4][2] = {{w.nx, w.nz}, {w.tx, w.tz}, {-w.nx, -w.nz}, {-w.tx, -w.tz}};
  for (int k = 0; k < 4; k++) { const At s = facing(c[k], c[(k + 1) % 4], N[k][0], N[k][1]); blank_wall::wall(out, s(0, 0), s(s.L, 0), s.nx, s.nz, YR + .5, T, STEEL, blank_wall::RIBS, false); }
  moscone_hall::flat(out, w, u0, u1, o1, o0, T - .02, true, {.45, .45, .44}, CONC);
  return true;
}

// the entrance hall of Moscone North: w runs along the old front, the hall stands `deep` before it
inline void northHall(MeshBuilder& out, const At& w, double deep = 6.6, double high = 6.2) {
  const double METAL = surfaceTag("metal"), CONC = surfaceTag("concrete"), PANEL = surfaceTag("panel"), L = w.L; const At f = blank_wall::along(w(0, deep), w(L, deep), w.nx, w.nz);
  const auto pane = [&](const At& g) { block(out, g, g.L / 2, -.1, -.12, g.L / 2, .4, .08, DARK, CONC); moscone_hall::glass(out, g, 0, g.L, .3, high, 0, moscone_hall::CLEAR, moscone_hall::FRAME_LT, 2.0, 3.1, true); };
  pane(f); for (int s : {-1, 1}) pane(moscone_hall::turned(w, s < 0 ? 0 : L, deep, 0, s));
  if (LM_LEVEL < 2) { const int k = std::max(2, (int)std::lround(L / 4)); for (int i = 0; i <= k; i++) { const P2 p = f(std::clamp(L * i / k, .3, L - .3), .75); prism(out, p.x, p.z, 0, high + .02, .11, 8, STEEL, METAL, .11); } }
  block(out, w, L / 2, high + .2, 0, L / 2 + .8, .2, (deep + 1.5) / 2, WHITE, METAL); moscone_hall::flat(out, w, -.8, L + .8, 0, deep + 1.5, high - .005, false, moscone_hall::SOFFIT, PANEL);
  entrance(out, f, L / 2, 0, 0, "", 0, 0);
  if (!LM_LEVEL) moscone_hall::word(out, f, "MOSCONE NORTH", L / 2, high - .55, 1.0, .6, std::min(L - 2, 10.0), {.92, .92, .90}, "front");   // before the posts, under the roof: above it stands MOSCONE CENTER
}
}  // namespace moscone_west
}  // namespace geo
