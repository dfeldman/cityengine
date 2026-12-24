// shop_glass.hpp (port): rooms behind the shop windows of landmarks, one call for all: behind(mb, name) after a model is built. Every upright pane of glass at the foot of a listed model
// asks for a photographed room (MeshBuilder.shopPanes; drawn by ground_port.h). A new landmark: one line in KINDS, its name and what it sells (shop_rooms.hpp).
#pragma once
#include <algorithm>
#include <array>
#include <cmath>
#include <map>
#include <string>
#include <vector>
#include "../mesh_builder.hpp"
#include "models.hpp"

namespace geo {
namespace shop_glass {
constexpr double FOOT = 2.2, LOW = 1.3, TALL = 3.35, NARROW = 0.75, WIDE = 3.4, OUT = 0.03, OUT_VITRINE = 0.13, KICK = 0.35, REST = 2.0;   // a pane's foot at most, its least height, a room's height over its floor (the photographs end at 3.4: SHOP_ROOM_H), its least width, one room's width; the least of a second storey
constexpr size_t MOST = 400;   // panes a model
inline const std::map<std::string, std::vector<const char*>>& kinds() { static const std::vector<const char*> store{"clothes", "gifts", "clothes", "store"}, food{"restaurant", "gifts", "sweets", "diner"}, hotel{"restaurant", "clothes", "gallery"}, arcade{"gifts", "gallery", "restaurant", "clothes"};
  static const std::map<std::string, std::vector<const char*>> m{{"ferryBuilding", food}, {"macys", store}, {"macysMens", store}, {"saks", store}, {"tiffany", {"gifts"}}, {"neimanMarcus", store}, {"gumps", {"gifts", "gallery"}}, {"vcMorris", {"gallery"}}, {"hallidieBuilding", store}, {"fourFiftySutter", store},
    {"iMagninGrant", store}, {"elkanGunst", store}, {"medicoDental", store}, {"nativeSons", store}, {"gearyBillboardBlock", store}, {"sutterStocktonGarage", store}, {"westinStFrancis", hotel}, {"grandHyatt", hotel}, {"marriottUnionSquare", hotel}, {"beaconGrand", hotel}, {"jwMarriott", hotel}, {"chancellorHotel", hotel}, {"hotelUnionSquare", hotel}, {"hotelNikko", hotel}, {"kensingtonPark", hotel}, {"donatello", hotel}, {"hotelG", hotel}, {"camptonPlace", hotel},
    {"fogHarborFront", {"restaurant"}}, {"playersBubbaFront", {"diner", "gifts"}},
    {"galeriesLafayette", store}, {"galeriesHomme", store}, {"galeriesMaison", store}, {"printempsMain", store}, {"printempsWest", store}, {"printempsNorth", store}, {"samaritaine", store}, {"samaritaineRivoli", store}, {"bhv", store}, {"bonMarche", store}, {"passagePanoramas", arcade}, {"passageJouffroy", arcade}, {"galerieVivienne", arcade}};
  return m; }
inline bool is(const double* c, double r, double g, double b) { return std::fabs(c[0] - r) < .004 && std::fabs(c[1] - g) < .004 && std::fabs(c[2] - b) < .004; }
/** is this pane behind something: at a quarter, the middle and three quarters of its width, a face of the model within 0.6 m in front of it */
template <class Pos, class Ix> inline bool hidden(const Pos& P, const Ix& I, const V3& a, const V3& b, double h, double nx, double nz) {
  const double HIDE = 0.6, x0 = std::min(a[0], b[0]) - HIDE, x1 = std::max(a[0], b[0]) + HIDE, z0 = std::min(a[2], b[2]) - HIDE, z1 = std::max(a[2], b[2]) + HIDE, y = a[1] + h * 0.5; const double ks[3] = {0.23, 0.46, 0.79}; bool hit[3] = {false, false, false};
  for (size_t t = 0; t + 2 < I.size(); t += 3) {
    const size_t i = (size_t)I[t] * 3, j = (size_t)I[t + 1] * 3, k = (size_t)I[t + 2] * 3; if (std::max({P[i + 1], P[j + 1], P[k + 1]}) < y || std::min({P[i + 1], P[j + 1], P[k + 1]}) > y) continue;
    if (std::max({P[i], P[j], P[k]}) < x0 || std::min({P[i], P[j], P[k]}) > x1 || std::max({P[i + 2], P[j + 2], P[k + 2]}) < z0 || std::min({P[i + 2], P[j + 2], P[k + 2]}) > z1) continue;
    const V3 u{P[j] - P[i], P[j + 1] - P[i + 1], P[j + 2] - P[i + 2]}, v{P[k] - P[i], P[k + 1] - P[i + 1], P[k + 2] - P[i + 2]}, n{u[1] * v[2] - u[2] * v[1], u[2] * v[0] - u[0] * v[2], u[0] * v[1] - u[1] * v[0]}; const double dn = n[0] * nx + n[2] * nz; if (std::fabs(dn) < 1e-9) continue;
    for (int q = 0; q < 3; q++) if (!hit[q]) { const double ox = a[0] + (b[0] - a[0]) * ks[q], oz = a[2] + (b[2] - a[2]) * ks[q], d = (n[0] * (P[i] - ox) + n[1] * (P[i + 1] - y) + n[2] * (P[i + 2] - oz)) / dn; if (d < .002 || d > HIDE) continue;
      const V3 p{ox + nx * d - P[i], y - P[i + 1], oz + nz * d - P[i + 2]}; const double nn = n[0] * n[0] + n[1] * n[1] + n[2] * n[2], g = (n[0] * (u[1] * p[2] - u[2] * p[1]) + n[1] * (u[2] * p[0] - u[0] * p[2]) + n[2] * (u[0] * p[1] - u[1] * p[0])) / nn, e = (n[0] * (p[1] * v[2] - p[2] * v[1]) + n[1] * (p[2] * v[0] - p[0] * v[2]) + n[2] * (p[0] * v[1] - p[1] * v[0])) / nn; hit[q] = g >= 0 && e >= 0 && g + e <= 1; }
    if (hit[0] && hit[1] && hit[2]) return true;
  }
  return false; }
/** returns the panes asked for (0: not listed, or its own builder has asked already) */
inline size_t behind(MeshBuilder& mb, const std::string& name) {
  const auto k = kinds().find(name); if (k == kinds().end() || !mb.shopPanes.empty()) return 0;
  static const double GL = surfaceTag("glass"); const auto& I = mb.indices; const auto& P = mb.positions; const auto& N = mb.normals; const auto& C = mb.colors; std::vector<ShopPane> over;   // (the storeys over the shops come last, so that no street front goes without)
  bool shows = false; for (size_t v = 0; v + 3 < C.size() && !shows; v += 4) shows = is(&C[v], 0xbf / 255., 0xa0 / 255., 0x78 / 255.);   // a store with painted display windows: they are its glass, not their dark frames and goods
  for (size_t i = 0, step = 3; i + 5 < I.size() && mb.shopPanes.size() < MOST; i += step) {   // (a single triangle, a roof's or a gable's, puts the pairs after it out of step with six)
    step = 3;
    const size_t b = I[i]; bool quad = I[i + 3] == b && b + 3 < P.size() / 3; for (size_t j = 0; j < 6; j++) quad = quad && I[i + j] >= b && I[i + j] <= b + 3; if (quad) step = 6; if (!quad || std::fabs(N[b * 3 + 1]) > .02) continue;
    const double* c = &C[b * 4]; const double most = std::max({c[0], c[1], c[2]}); const bool vitrine = is(c, 0xbf / 255., 0xa0 / 255., 0x78 / 255.), lit = is(c, 0x94 / 255., 0x85 / 255., 0x6a / 255.);
    if (shows ? !vitrine : !lit && !(most < .42 && c[2] >= c[0] - .03 && (c[3] == GL || c[2] >= c[0] + .005))) continue;   // the glass of the listed models: dark and not brown, or lit from within
    double y0 = 1e9, y1 = -1e9, nx = N[b * 3], nz = N[b * 3 + 2]; const double L = std::hypot(nx, nz); if (L < .9) continue; nx /= L; nz /= L; const double tx = -nz, tz = nx;   // (the way the shader runs along a wall, SHOP told.y, and every ordinary shop: (-nz, nx); the other way the room's picture runs against the view and smears)
    double u0 = 1e9, u1 = -1e9, d0 = 1e9, d1 = -1e9;
    for (size_t j = b; j < b + 4; j++) { const double x = P[j * 3], y = P[j * 3 + 1], z = P[j * 3 + 2], u = x * tx + z * tz, d = x * nx + z * nz; y0 = std::min(y0, y); y1 = std::max(y1, y); u0 = std::min(u0, u); u1 = std::max(u1, u); d0 = std::min(d0, d); d1 = std::max(d1, d); }
    const bool sunk = y0 < -.05; if (sunk) y0 = KICK;   // a glass wall that runs on into the ground
    if (y0 > FOOT || y1 - y0 < LOW || u1 - u0 < NARROW || d1 - d0 > .05) continue;
    bool upright = true; for (size_t j = b; j < b + 4; j++) { const double y = std::max(y0, P[j * 3 + 1]); upright = upright && (y - y0 < .05 || y1 - y < .05); } if (!upright) continue;
    const int n = std::max(1, (int)std::ceil((u1 - u0) / WIDE)); const double w = (u1 - u0) / n, d = d1 + (vitrine ? OUT_VITRINE : OUT);
    for (int q = 0; q < n; q++) { const double a = u0 + w * q, e = a + w; ShopPane p; p.ax = tx * a + nx * d; p.az = tz * a + nz * d; p.bx = tx * e + nx * d; p.bz = tz * e + nz * d; p.nx = nx; p.nz = nz; const double floor = std::min(y0, 0.0); if (hidden(P, I, {p.ax, y0, p.az}, {p.bx, y0, p.bz}, std::min(y1 - y0, TALL), nx, nz)) continue;
      p.seed = std::floor(std::fabs(a * 13 + d * 7)); p.kind = k->second[(size_t)(p.seed / 3) % k->second.size()];
      for (int f = 0; f < 2; f++) { p.foot = floor + f * TALL; p.top = y1; p.y = f ? p.foot : y0; p.h = std::min(y1, p.foot + TALL) - p.y; if (f && p.h < REST) break; p.seed += f; (f ? over : mb.shopPanes).push_back(p); } }   // a room of a storey's true height, its ceiling TALL over its floor however high the glass begins; what is left of a tall window shows the floor over it
  }
  for (const ShopPane& p : over) if (mb.shopPanes.size() < MOST) mb.shopPanes.push_back(p);
  return mb.shopPanes.size();
}
}  // namespace shop_glass
}  // namespace geo
