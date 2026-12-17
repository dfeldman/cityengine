// landmarks/paris/versailles/minor/trianon-garden.ts (+ trianon-garden-data.ts) — the Trianon gardens' small works: copings round OSM's basins,
// the Pavillon français, the Pavillon frais, the Buffet d'eau, the two Trois Enfants fountains and the Fontaine de l'Amour (11 builders).
// Line-by-line port, `// trianon-garden.ts:N` tags. File-local names live in geo::trianon_garden_ts. sweptTube (monuments/minor/monument-kit.ts:184)
// is ported here as the only monument-kit helper this file reads.
#pragma once
#include <algorithm>
#include <array>
#include <cmath>
#include <functional>
#include <map>
#include <string>
#include <vector>

#include "../jsnum.hpp"
#include "../js_trig.hpp"
#include "fit.hpp"
#include "kit.hpp"
#include "models.hpp"
#include "parts.hpp"
#include "paris_monuments_common.hpp"

namespace geo {
namespace trianon_garden_ts {

using Pt = std::array<double, 2>;
using Pts = std::vector<Pt>;

// trianon-garden-data.ts:7 TRIANON_RINGS
inline const std::map<std::string, Pts>& TRIANON_RINGS() {
  static const std::map<std::string, Pts> M = {
  {"pf", {{-5.9, 0.4}, {-4.7, -3.5}, {-6.8, -7.2}, {-2.4, -9.6}, {-0.4, -5.8}, {3.5, -4.7}, {7.2, -6.8}, {9.6, -2.4}, {5.9, -0.4}, {4.7, 3.5}, {6.8, 7.2}, {2.4, 9.6}, {0.4, 5.8}, {-3.5, 4.7}, {-7.2, 6.8}, {-9.6, 2.4}}},
  {"buffet", {{-6.8, 2.4}, {-6.6, 0.7}, {-5.7, -1.0}, {-4.3, -2.8}, {-2.4, -4.5}, {-0.2, -6.0}, {0.0, -5.7}, {0.9, -4.3}, {1.7, -4.5}, {2.6, -4.2}, {3.5, -3.4}, {4.2, -2.4}, {4.7, -1.2}, {4.8, -0.1}, {4.6, 0.8}, {4.0, 1.4}, {4.8, 2.9}, {5.2, 3.3}, {2.7, 4.3}, {0.3, 5.1}, {-2.0, 5.5}, {-3.9, 5.3}, {-5.4, 4.7}, {-6.4, 3.7}}},
  {"plat", {{-10.0, 19.6}, {1.0, 13.0}, {19.0, 10.2}, {34.1, 2.0}, {30.8, -3.8}, {33.7, -5.8}, {35.3, -8.2}, {36.5, -11.2}, {36.8, -14.8}, {36.2, -18.2}, {34.3, -21.4}, {32.5, -23.4}, {29.8, -25.0}, {27.1, -25.9}, {24.1, -26.1}, {21.1, -25.4}, {19.1, -24.6}, {15.9, -30.3}, {0.4, -21.4}, {-10.3, -7.8}, {-21.8, -1.1}, {-24.1, 1.9}, {-23.7, 2.6}, {-26.5, 4.3}, {-28.8, 5.8}, {-30.6, 7.9}, {-31.8, 10.6}, {-32.1, 13.4}, {-31.8, 15.6}, {-30.7, 18.3}, {-29.0, 20.2}, {-26.9, 21.7}, {-24.1, 22.5}, {-21.4, 22.5}, {-19.0, 22.1}, {-16.9, 21.0}, {-14.2, 19.4}, {-13.9, 20.0}}},
  {"fer", {{-30.1, -7.6}, {-26.4, -3.4}, {-24.3, -1.6}, {-21.4, 1.0}, {-19.0, 3.2}, {-16.7, 5.6}, {-14.7, 8.2}, {-13.1, 10.5}, {-12.3, 11.9}, {-10.1, 13.1}, {-4.2, 10.6}, {-3.5, 12.5}, {-1.6, 11.6}, {-0.6, 14.0}, {0.2, 15.8}, {0.9, 16.7}, {2.1, 17.7}, {3.4, 18.2}, {5.2, 18.3}, {6.5, 18.1}, {7.9, 17.7}, {9.3, 16.7}, {10.2, 15.4}, {10.8, 13.8}, {11.0, 12.6}, {10.9, 11.2}, {10.4, 9.7}, {9.3, 7.1}, {11.1, 6.4}, {10.4, 4.5}, {16.9, 1.8}, {17.0, 1.0}, {17.4, -0.1}, {17.4, -0.7}, {16.8, -3.3}, {16.2, -5.9}, {16.2, -7.8}, {16.4, -11.3}, {16.7, -16.5}, {17.0, -20.0}, {17.0, -22.7}, {16.7, -26.3}, {14.7, -25.2}, {13.5, -23.7}, {11.3, -22.0}, {8.1, -20.4}, {5.1, -19.2}, {5.4, -18.2}, {-16.4, -9.3}, {-16.7, -10.3}, {-20.5, -8.8}, {-22.0, -8.4}, {-24.1, -8.0}, {-26.1, -7.9}, {-27.4, -8.0}, {-28.2, -8.2}}},
  {"trefle", {{28.4, -3.6}, {30.4, -7.5}, {31.1, -11.8}, {30.5, -16.1}, {28.6, -20.0}, {25.5, -23.1}, {21.6, -25.2}, {17.3, -25.9}, {13.0, -25.3}, {6.3, -35.2}, {-4.5, -27.5}, {-8.2, -29.8}, {-12.5, -30.8}, {-16.9, -30.4}, {-20.8, -28.5}, {-24.0, -25.5}, {-26.0, -21.6}, {-26.6, -17.3}, {-25.7, -13.0}, {-35.9, -5.8}, {-29.4, 4.6}, {-31.4, 8.8}, {-31.9, 13.5}, {-30.9, 18.1}, {-28.4, 22.1}, {-24.7, 25.0}, {-20.3, 26.6}, {-15.6, 26.7}, {-8.9, 37.4}, {3.4, 28.9}, {7.1, 31.2}, {11.4, 32.1}, {15.8, 31.6}, {19.7, 29.7}, {22.9, 26.6}, {24.8, 22.7}, {25.3, 18.3}, {24.4, 14.0}, {35.1, 6.4}}},
  {"gerbe", {{-4.6, 7.3}, {-2.8, 8.1}, {-0.8, 8.5}, {1.2, 8.4}, {3.2, 7.8}, {4.9, 6.9}, {6.4, 5.5}, {7.5, 3.8}, {8.2, 2.0}, {8.5, -0.1}, {8.2, -2.1}, {7.6, -3.9}, {6.5, -5.6}, {5.0, -7.0}, {3.1, -8.0}, {1.1, -8.6}, {-1.1, -8.6}, {-3.2, -8.1}, {-5.0, -7.1}, {-6.6, -5.7}, {-7.8, -4.0}, {-8.5, -2.0}, {-8.7, 0.2}, {-8.4, 2.3}, {-7.6, 4.2}, {-6.3, 5.9}}},
  {"laocoon", {{-8.4, -3.9}, {-1.0, 9.0}, {-0.2, 8.5}, {0.3, 9.3}, {1.0, 10.0}, {1.6, 10.4}, {2.3, 10.7}, {3.2, 10.8}, {4.2, 10.8}, {5.2, 10.6}, {5.9, 10.1}, {6.8, 9.5}, {7.2, 9.0}, {7.6, 8.2}, {7.9, 7.2}, {8.0, 6.0}, {7.7, 5.0}, {7.5, 4.3}, {8.2, 3.9}, {7.0, 1.7}, {0.9, -9.2}, {0.1, -8.7}, {-0.7, -9.7}, {-1.5, -10.4}, {-2.2, -10.8}, {-3.2, -11.0}, {-4.1, -11.0}, {-5.1, -10.8}, {-5.8, -10.5}, {-6.5, -10.0}, {-7.1, -9.4}, {-7.5, -8.8}, {-7.8, -8.0}, {-8.0, -7.2}, {-8.0, -6.0}, {-7.9, -5.3}, {-7.5, -4.3}}},
  {"oiseaux", {{-5.1, 1.7}, {-4.2, 3.2}, {-2.8, 4.4}, {-1.3, 5.0}, {0.4, 5.1}, {1.9, 4.7}, {3.3, 3.8}, {4.4, 2.6}, {5.0, 1.1}, {5.1, -0.6}, {4.7, -2.2}, {3.8, -3.5}, {2.4, -4.7}, {0.7, -5.3}, {-1.1, -5.3}, {-2.8, -4.6}, {-4.2, -3.5}, {-5.1, -1.9}, {-5.4, -0.1}}},
  {"poissons", {{-4.9, 1.7}, {-3.9, 3.4}, {1.5, 5.1}, {3.3, 4.2}, {5.0, -1.7}, {3.9, -3.5}, {-1.6, -5.1}, {-3.3, -4.2}}},
  {"amour", {{2.0, 0.3}, {1.8, 0.9}, {1.4, 1.5}, {0.8, 1.8}, {0.2, 2.0}, {-0.5, 1.9}, {-1.1, 1.7}, {-1.5, 1.2}, {-1.9, 0.7}, {-2.0, 0.1}, {-1.9, -0.6}, {-1.6, -1.1}, {-1.2, -1.6}, {-0.6, -1.9}, {0.1, -2.0}, {0.8, -1.9}, {1.3, -1.5}, {1.8, -1.0}, {2.0, -0.4}}},
  };
  return M;
}

// trianon-garden.ts:30
inline Ring toP2(const Pts& r, double k = 1) { Ring o; for (const auto& p : r) o.push_back({p[0] * k, p[1] * k}); return o; }

// monument-kit.ts:184 sweptTube
inline void sweptTube(MeshBuilder& out, const std::vector<V3>& path, const std::function<double(double)>& rr, int n, const Rgb& c, bool caps = true) {
  struct R { std::vector<V3> p, nn; V3 c, t; };
  std::vector<R> rings;
  for (size_t i = 0; i < path.size(); i++) {
    const V3 a = path[i == 0 ? 0 : i - 1], b = path[std::min(path.size() - 1, i + 1)];
    V3 t{b[0] - a[0], b[1] - a[1], b[2] - a[2]};
    const double tl = jsOr1(jsHypot({t[0], t[1], t[2]}));
    t = {t[0] / tl, t[1] / tl, t[2] / tl};
    V3 s{t[2], 0, -t[0]};
    const double sl = jsHypot({s[0], s[2]});
    s = sl < 1e-3 ? V3{1, 0, 0} : V3{s[0] / sl, 0, s[2] / sl};
    const V3 u{t[1] * s[2] - t[2] * s[1], t[2] * s[0] - t[0] * s[2], t[0] * s[1] - t[1] * s[0]};
    const double r = rr((double)i / (path.size() - 1));
    std::vector<V3> p, nn;
    for (int k = 0; k < n; k++) {
      const double th = ((double)k / n) * M_PI * 2;
      const V3 d{s[0] * jsCos(th) + u[0] * jsSin(th), s[1] * jsCos(th) + u[1] * jsSin(th), s[2] * jsCos(th) + u[2] * jsSin(th)};
      nn.push_back(d);
      p.push_back({path[i][0] + d[0] * r, path[i][1] + d[1] * r, path[i][2] + d[2] * r});
    }
    rings.push_back({p, nn, path[i], t});
  }
  for (size_t i = 0; i + 1 < rings.size(); i++) {
    const R& A = rings[i];
    const R& B = rings[i + 1];
    for (int k = 0; k < n; k++) {
      const int k2 = (k + 1) % n;
      const V3 m{A.nn[k][0] + A.nn[k2][0], A.nn[k][1] + A.nn[k2][1], A.nn[k][2] + A.nn[k2][2]};
      const double ml = jsOr1(jsHypot({m[0], m[1], m[2]}));
      out.quad({{A.p[k], A.p[k2], B.p[k2], B.p[k]}}, {m[0] / ml, m[1] / ml, m[2] / ml}, UVQ, c, FIXED);
    }
  }
  if (!caps) return;
  for (int ci = 0; ci < 2; ci++) {
    const R& Rg = ci == 0 ? rings.front() : rings.back();
    const double sg = ci == 0 ? -1 : 1;
    const V3 nrm{Rg.t[0] * sg, Rg.t[1] * sg, Rg.t[2] * sg};
    for (int k = 0; k < n; k++) {
      const int k2 = (k + 1) % n;
      out.quad({{Rg.c, Rg.p[k], Rg.p[k2], Rg.c}}, nrm, UVQ, c, FIXED);
    }
  }
}

// trianon-garden.ts:36 RIM
struct RimT { const char* stone; double w, h, below, slope; };
constexpr RimT RIM{"#cdc7b6", 0.42, 0.2, 0.15, 0.35};

struct CopeOpts { std::optional<double> w, h, lift; std::optional<std::string> c; };

// trianon-garden.ts:39 a stone coping `w` wide laid along a closed outline, each stretch at the ground under its middle
inline void coping(MeshBuilder& out, const Fit& fit, const Pts& pts, const CopeOpts& o = {}) {
  const double w = o.w.value_or(RIM.w), h = o.h.value_or(RIM.h);
  const Rgb c = hex(o.c.value_or(RIM.stone));
  const Ring ring = monuments::ccw(toP2(pts));
  auto gAt = [&](double x, double z) -> double { return fit.groundAt ? fit.groundAt(x, z) : fit.grade.value_or(0); };
  double wl = INFINITY;
  for (const P2& p : ring) wl = jsMin(wl, gAt(p.x, p.z));
  for (size_t i = 0; i < ring.size(); i++) {
    const EdgeAt e = edgeAt(ring, i);
    if (e.L < 0.05) continue;
    const double g = jsMin(jsMax(gAt(e.mid.x, e.mid.z), wl), wl + RIM.slope) + o.lift.value_or(0);
    boxAlong(out, e.mid.x + e.nx * w / 2, g + (h - RIM.below) / 2, e.mid.z + e.nz * w / 2, e.L / 2 + w / 2, (h + RIM.below) / 2, w / 2, e.heading, c);
  }
}

// trianon-garden.ts:56 STANDIN
constexpr bool ST_CHILDREN = false, ST_AMOUR = true, ST_BUFFET = false, ST_PAVILIONROOF = false;
inline const char* LEAD = "#4d4f46";
inline const char* BRONZE = "#4a3f2e";

// trianon-garden.ts:60 a small figure stand-in: a tapering body with a head, `h` tall
inline void figure(MeshBuilder& out, double x, double z, double y0, double h, const std::string& c) {
  const Rgb col = hex(c);
  prism(out, x, z, y0, y0 + h * 0.78, h * 0.17, 6, col, 0, h * 0.09);
  dome(out, x, z, y0 + h * 0.76, h * 0.11, h * 0.2, col, 8);
}

// trianon-garden.ts:73 children
struct ChildT { double drum, rock; int kids; double kidH; };
constexpr ChildT CHILDREN{0.85, 0.8, 3, 0.75};

inline void children(MeshBuilder& out, const Fit& fit, const char* key) {
  const ChildT C = CHILDREN;
  const double g = fit.groundAt ? fit.groundAt(0, 0) : fit.grade.value_or(0);
  coping(out, fit, TRIANON_RINGS().at(key));
  prism(out, 0, 0, g - 0.45, g + 0.02, C.drum, 12, hex("#8d887a"));
  prism(out, 0, 0, g, g + 0.3, C.rock, 9, hex(LEAD), 0, C.rock * 0.8);
  if (ST_CHILDREN) for (int i = 0; i < C.kids; i++) {
    const double a = ((double)i / C.kids) * M_PI * 2 + 0.5;
    figure(out, jsCos(a) * 0.3, jsSin(a) * 0.3, g + 0.28, C.kidH, LEAD);
  }
}

// trianon-garden.ts:92 AMOUR
struct AmourT { double coping, dolphinLen, rise, cupidH; };
constexpr AmourT AMOUR{0.3, 1.7, 0.9, 0.65};

// trianon-garden.ts:115 PF
struct PFT {
  const char* stone; const char* stoneDark; const char* roofLead; const char* glass; const char* frame; const char* urnCol;
  double plinthK, plinthH, wall, corniceH, corniceD, bal, pitch;
  double winW, winH, winSill, winProud;
  double cabR, cabH;
  double statueH, statuePlinth, urnR, urnH;
};
constexpr PFT PF{"#d9d0b9", "#c4baa2", "#7b8082", "#3f4a47", "#b9c2a8", "#cfc7b2", 1.03, 0.5, 6.1, 0.4, 0.32, 0.95, 0.42, 1.25, 3.2, 0.75, 0.05, 3.4, 1.5, 1.5, 0.55, 0.22, 0.7};

// trianon-garden.ts:180 PFR
struct PFRT {
  const char *green, *greenDark, *trim, *glass, *lattice, *roof, *urn;
  double hw, hd, wall, cornice, rail;
  double doorW, doorH;
  double winW, winH, winSill, winAt;
  double pierX, pierFront, pierSide, pierH, pierPlinth, pierCap;
  double galLen, galH, galPitch, galBar;
};
constexpr PFRT PFR{"#a3b296", "#7f9275", "#c9d1b7", "#38403d", "#6f8a6a", "#808684", "#5d7b62", 4.8, 3.2, 4.3, 0.35, 0.7, 1.5, 3.3,
                   1.2, 2.5, 0.9, 2.7, 6.3, 1.4, 1.3, 5.4, 0.8, 0.35, 5.2, 2.7, 0.32, 0.05};

// trianon-garden.ts:196 a lattice wall from (x, z0) forward (-z) `len`, `h` high, standing on y0
inline void lattice(MeshBuilder& out, double x, double z0, double len, double y0, double h, const char* back, const char* bar, double pitch, double w) {
  const Rgb B = hex(back), R = hex(bar);
  block(out, x - 0.02, x + 0.02, z0 - len, z0, y0 + 0.15, y0 + h, B);
  for (double u = pitch; u < len - 0.05; u += pitch) block(out, x - 0.045, x + 0.045, z0 - u - w / 2, z0 - u + w / 2, y0 + 0.15, y0 + h, R);
  for (double v = 0.15 + pitch; v < h - 0.05; v += pitch) block(out, x - 0.045, x + 0.045, z0 - len, z0, y0 + v - w / 2, y0 + v + w / 2, R);
  block(out, x - 0.08, x + 0.08, z0 - len, z0, y0 + h, y0 + h + 0.08, R);
  block(out, x - 0.08, x + 0.08, z0 - len, z0, y0, y0 + 0.15, R);
  for (const double zz : {z0 - len, z0 - len / 2}) block(out, x - 0.1, x + 0.1, zz - 0.07, zz + 0.07, y0, y0 + h + 0.08, R);
}

// trianon-garden.ts:249 BUF
struct BUFT {
  const char *red, *redDark, *grey, *white, *gold, *dark;
  double x0, x1, zf, zb;
  double low, mid, midBack, top, topHw;
  double bowlR, bowlSide, bowlY, bowlAt;
};
constexpr BUFT BUF{"#cfb0a4", "#a88a82", "#7d7f80", "#e4dfd2", "#b39a58", "#2f2a2c", -5.6, 4.6, 1.2, 4.9, 1.9, 1.1, 0.9, 0.9, 2.0, 0.95, 0.6, 1.25, 3.2};

}  // namespace trianon_garden_ts

// trianon-garden.ts:48 the five rims
inline void versaillesRimPlatFond(MeshBuilder& out, const Fit& fit) { trianon_garden_ts::coping(out, fit, trianon_garden_ts::TRIANON_RINGS().at("plat")); }
inline void versaillesRimFerACheval(MeshBuilder& out, const Fit& fit) { trianon_garden_ts::coping(out, fit, trianon_garden_ts::TRIANON_RINGS().at("fer")); }
inline void versaillesRimTrefle(MeshBuilder& out, const Fit& fit) { trianon_garden_ts::coping(out, fit, trianon_garden_ts::TRIANON_RINGS().at("trefle")); }
inline void versaillesRimPetiteGerbe(MeshBuilder& out, const Fit& fit) { trianon_garden_ts::coping(out, fit, trianon_garden_ts::TRIANON_RINGS().at("gerbe")); }
inline void versaillesRimLaocoon(MeshBuilder& out, const Fit& fit) { trianon_garden_ts::coping(out, fit, trianon_garden_ts::TRIANON_RINGS().at("laocoon")); }

// trianon-garden.ts:86
inline void versaillesFontaineEnfantsOiseaux(MeshBuilder& out, const Fit& fit) { trianon_garden_ts::children(out, fit, "oiseaux"); }
inline void versaillesFontaineEnfantsPoissons(MeshBuilder& out, const Fit& fit) { trianon_garden_ts::children(out, fit, "poissons"); }

// trianon-garden.ts:97 Marsy's Love astride a dolphin
inline void versaillesFontaineAmour(MeshBuilder& out, const Fit& fit) {
  using namespace trianon_garden_ts;
  const AmourT A = AMOUR;
  const double g = fit.groundAt ? fit.groundAt(0, 0) : fit.grade.value_or(0);
  coping(out, fit, TRIANON_RINGS().at("amour"), {A.coping});
  if (!ST_AMOUR) return;
  prism(out, 0, 0, g - 0.4, g + 0.02, 0.55, 10, hex("#8d887a"));
  std::vector<V3> path;
  for (int i = 0; i <= 10; i++) {
    const double t = i / 10.0, x = (t - 0.5) * A.dolphinLen;
    path.push_back({x, g + 0.05 + A.rise * jsSin(t * M_PI) * (1 - 0.35 * t) + 0.1, 0.05 * jsSin(t * 6)});
  }
  sweptTube(out, path, [](double t) { return 0.2 * (1 - 0.8 * std::fabs(t - 0.35)) + 0.03; }, 8, hex(BRONZE));
  block(out, A.dolphinLen / 2 - 0.05, A.dolphinLen / 2 + 0.2, -0.22, 0.22, g + 0.08, g + 0.14, hex(BRONZE));
  figure(out, 0, 0.02, g + 0.05 + A.rise * 0.95, A.cupidH, BRONZE);
}

// trianon-garden.ts:129 the Pavillon français
inline void versaillesPavillonFrancais(MeshBuilder& out, const Fit& fit) {
  using namespace trianon_garden_ts;
  const PFT& P = trianon_garden_ts::PF;
  const double g = fit.grade.value_or(0);
  const Ring plan = monuments::ccw(toP2(TRIANON_RINGS().at("pf")));
  const Rgb stone = hex(P.stone);
  // trianon-garden.ts:133 plinth: the plan blown up a little, under the walls
  Ring pl;
  for (const P2& p : plan) pl.push_back({p.x * P.plinthK, p.z * P.plinthK});
  for (size_t i = 0; i < pl.size(); i++) {
    const EdgeAt e = edgeAt(pl, i);
    out.quad({{{e.a.x, g - 0.4, e.a.z}, {e.b.x, g - 0.4, e.b.z}, {e.b.x, g + P.plinthH, e.b.z}, {e.a.x, g + P.plinthH, e.a.z}}}, {e.nx, 0, e.nz}, UVQ, shade(stone, 0.9), 0);
  }
  capPolygonWithHoles(out, {pl}, g + P.plinthH, shade(stone, 0.92), 0);
  const double y0 = g + P.plinthH, y1 = y0 + P.wall;
  for (size_t i = 0; i < plan.size(); i++) {
    const EdgeAt e = edgeAt(plan, i);
    out.quad({{{e.a.x, y0, e.a.z}, {e.b.x, y0, e.b.z}, {e.b.x, y1, e.b.z}, {e.a.x, y1, e.a.z}}}, {e.nx, 0, e.nz}, UVQ, stone, 0);
    if (e.L < 2.2) continue;
    const double w = jsMin(P.winW, e.L - 0.9);
    boxAlong(out, e.mid.x + e.nx * P.winProud, y0 + P.winSill + P.winH / 2, e.mid.z + e.nz * P.winProud, w / 2 + 0.12, P.winH / 2 + 0.12, 0.04, e.heading, hex(P.stoneDark));
    boxAlong(out, e.mid.x + e.nx * (P.winProud + 0.04), y0 + P.winSill + P.winH / 2, e.mid.z + e.nz * (P.winProud + 0.04), w / 2, P.winH / 2, 0.03, e.heading, hex(P.glass));
    boxAlong(out, e.mid.x + e.nx * (P.winProud + 0.08), y0 + P.winSill + P.winH / 2, e.mid.z + e.nz * (P.winProud + 0.08), 0.03, P.winH / 2, 0.02, e.heading, hex(P.frame));
  }
  monuments::band(out, plan, y1 - 0.02, P.corniceH, P.corniceD, shade(stone, 1.04));
  const double top = y1 + P.corniceH;
  capPolygonWithHoles(out, {plan}, top, hex(P.roofLead), 0);
  monuments::band(out, plan, top, 0.28, 0.12, shade(stone, 1.02));
  monuments::band(out, plan, top + P.bal - 0.14, 0.14, 0.18, shade(stone, 1.02));
  for (size_t i = 0; i < plan.size(); i++) {
    const EdgeAt e = edgeAt(plan, i);
    const int n = (int)jsMax(2, std::floor(e.L / P.pitch));
    for (int k = 0; k < n; k++) {
      const double u = (((double)k + 0.5) / n - 0.5) * (e.L - 0.3);
      boxAlong(out, e.mid.x + e.tx * u - e.nx * 0.02, top + 0.28 + (P.bal - 0.42) / 2, e.mid.z + e.tz * u - e.nz * 0.02, 0.05, (P.bal - 0.42) / 2, 0.05, e.heading, shade(stone, 1.06));
    }
  }
  const double cr = P.cabR, ch = P.cabH, cy = top;
  prism(out, 0, 0, cy, cy + ch, cr, 8, shade(stone, 1.0), 0, cr, true, M_PI / 8);
  prism(out, 0, 0, cy + ch, cy + ch + 0.3, cr + 0.3, 8, shade(stone, 1.04), 0, cr + 0.3, true, M_PI / 8);
  prism(out, 0, 0, cy + ch + 0.3, cy + ch + 0.75, cr + 0.1, 8, shade(stone, 1.0), 0, cr + 0.1, true, M_PI / 8);
  prism(out, 0, 0, cy + ch + 0.75, cy + ch + 0.9, cr - 0.2, 8, hex(P.roofLead), 0, cr - 0.2, true, M_PI / 8);
  int outer = 0;
  for (const P2& p : plan) {
    const double r = jsHypot({p.x, p.z});
    if (r < 9) continue;
    const double k = 1 - 0.55 / r, x = p.x * k, z = p.z * k;
    if (outer++ % 2 == 0) {
      block(out, x - 0.4, x + 0.4, z - 0.4, z + 0.4, top, top + P.statuePlinth, shade(stone, 1.05));
      if (ST_PAVILIONROOF) {
        figure(out, x, z, top + P.statuePlinth, P.statueH, P.stone);
        figure(out, x + 0.45, z + 0.2, top + P.statuePlinth, P.statueH * 0.8, P.stone);
      }
    } else {
      prism(out, x, z, top, top + 0.25, 0.3, 6, hex(P.stone));
      prism(out, x, z, top + 0.25, top + P.urnH, P.urnR, 8, hex(P.urnCol), 0, P.urnR * 0.5);
      dome(out, x, z, top + P.urnH - 0.05, P.urnR * 1.1, 0.25, hex(P.urnCol), 8);
    }
  }
}

// trianon-garden.ts:211 the Pavillon frais
inline void versaillesPavillonFrais(MeshBuilder& out, const Fit& fit) {
  using namespace trianon_garden_ts;
  const PFRT& P = trianon_garden_ts::PFR;
  const double g = fit.grade.value_or(0);
  const Rgb G = hex(P.green), T = hex(P.trim);
  const double y1 = g + P.wall;
  block(out, -P.hw - 0.25, P.hw + 0.25, -P.hd - 0.25, P.hd + 0.25, g - 0.3, g + 0.3, shade(G, 0.9));
  block(out, -P.hw, P.hw, -P.hd, P.hd, g + 0.2, y1, G);
  block(out, -P.hw - 0.2, P.hw + 0.2, -P.hd - 0.2, P.hd + 0.2, y1, y1 + P.cornice, T);
  block(out, -P.hw, P.hw, -P.hd, P.hd, y1 + P.cornice, y1 + P.cornice + 0.1, hex(P.roof));
  const double ry = y1 + P.cornice;
  block(out, -P.hw - 0.1, P.hw + 0.1, -P.hd - 0.1, -P.hd + 0.1, ry, ry + P.rail, T);
  block(out, -P.hw - 0.1, P.hw + 0.1, P.hd - 0.1, P.hd + 0.1, ry, ry + P.rail, T);
  block(out, -P.hw - 0.1, -P.hw + 0.1, -P.hd, P.hd, ry, ry + P.rail, T);
  block(out, P.hw - 0.1, P.hw + 0.1, -P.hd, P.hd, ry, ry + P.rail, T);
  const double zf = -P.hd - 0.03;
  block(out, -P.doorW / 2 - 0.15, P.doorW / 2 + 0.15, zf - 0.03, zf, g + 0.3, g + 0.3 + P.doorH - 0.5, T);
  block(out, -P.doorW / 2, P.doorW / 2, zf - 0.06, zf - 0.03, g + 0.3, g + 0.3 + P.doorH - 0.5, hex(P.glass));
  dome(out, 0, zf - 0.03, g + 0.3 + P.doorH - 0.5, P.doorW / 2, 0.5, hex(P.glass), 10);
  for (const double s : {-1.0, 1.0}) {
    block(out, s * P.winAt - P.winW / 2 - 0.14, s * P.winAt + P.winW / 2 + 0.14, zf - 0.03, zf, g + P.winSill - 0.14, g + P.winSill + P.winH + 0.14, T);
    block(out, s * P.winAt - P.winW / 2, s * P.winAt + P.winW / 2, zf - 0.06, zf - 0.03, g + P.winSill, g + P.winSill + P.winH, hex(P.glass));
    block(out, s * P.winAt - 0.025, s * P.winAt + 0.025, zf - 0.08, zf - 0.06, g + P.winSill, g + P.winSill + P.winH, T);
  }
  for (const double s : {-1.0, 1.0}) {
    const double x = s * P.pierX, z = -P.hd - P.pierFront, h2 = P.pierSide / 2;
    block(out, x - h2 - 0.15, x + h2 + 0.15, z - h2 - 0.15, z + h2 + 0.15, g, g + P.pierPlinth, shade(G, 0.9));
    block(out, x - h2, x + h2, z - h2, z + h2, g + P.pierPlinth, g + P.pierH, G);
    for (const double f : {-1.0, 1.0}) {
      block(out, x - h2 * 0.7, x + h2 * 0.7, z + f * (h2 + 0.02) - 0.02, z + f * (h2 + 0.02) + 0.02, g + P.pierPlinth + 0.5, g + P.pierH - 0.5, hex(P.lattice));
      block(out, x + f * (h2 + 0.02) - 0.02, x + f * (h2 + 0.02) + 0.02, z - h2 * 0.7, z + h2 * 0.7, g + P.pierPlinth + 0.5, g + P.pierH - 0.5, hex(P.lattice));
    }
    block(out, x - h2 - 0.18, x + h2 + 0.18, z - h2 - 0.18, z + h2 + 0.18, g + P.pierH, g + P.pierH + P.pierCap, T);
    prism(out, x, z, g + P.pierH + P.pierCap, g + P.pierH + P.pierCap + 0.55, 0.3, 8, hex(P.urn), 0, 0.2);
    dome(out, x, z, g + P.pierH + P.pierCap + 0.5, 0.38, 0.35, hex(P.urn), 8);
    lattice(out, x + s * (h2 - 0.05), z, P.galLen, g, P.galH, P.greenDark, P.green, P.galPitch, P.galBar);
    block(out, s * (P.hw + 0.35) - 0.25, s * (P.hw + 0.35) + 0.25, -P.hd - 0.5, -P.hd, g, g + 2.9, G);
    block(out, s * (P.hw + 0.35) - 0.3, s * (P.hw + 0.35) + 0.3, -P.hd - 0.5, -P.hd, g + 2.9, g + 3.1, T);
  }
}

// trianon-garden.ts:262 the Grand Trianon's Buffet d'eau
inline void versaillesBuffetEau(MeshBuilder& out, const Fit& fit) {
  using namespace trianon_garden_ts;
  const BUFT& B = trianon_garden_ts::BUF;
  const double g = fit.grade.value_or(0);
  const Rgb red = hex(B.red);
  const double cx = (B.x0 + B.x1) / 2, hw = (B.x1 - B.x0) / 2;
  coping(out, fit, TRIANON_RINGS().at("buffet"), {0.45, 0.28, std::nullopt, std::string(B.white)});
  block(out, B.x0, B.x1, B.zf, B.zb, g - 0.4, g + 0.7, hex(B.grey));
  block(out, B.x0, B.x1, B.zf, B.zb, g + 0.7, g + B.low, red);
  for (const double u : {-1.0, 0.0, 1.0}) {
    const double x = cx + u * hw * 0.55;
    block(out, x - 1.15, x + 1.15, B.zf - 0.04, B.zf, g + 0.9, g + B.low - 0.25, hex(B.redDark));
    prism(out, x, B.zf - 0.06, g + B.low - 1.05, g + B.low - 0.9, 0.2, 8, hex(B.gold), 0, 0.2, true, 0);
  }
  block(out, B.x0 - 0.15, B.x1 + 0.15, B.zf - 0.15, B.zb + 0.1, g + B.low, g + B.low + 0.25, hex(B.white));
  const double bx[3] = {cx, cx - B.bowlAt, cx + B.bowlAt}, br[3] = {B.bowlR, B.bowlSide, B.bowlSide};
  for (int i = 0; i < 3; i++) {
    const double x = bx[i], r = br[i];
    prism(out, x, B.zf - 0.1, g + 0.5, g + B.bowlY, r * 0.25, 8, hex(B.white));
    prism(out, x, B.zf - 0.1 - r * 0.25, g + B.bowlY, g + B.bowlY + 0.2, r, 14, hex(B.white), 0, r * 0.35);
  }
  const double mz = B.zf + B.midBack, my = g + B.low + 0.25;
  block(out, B.x0 + 0.5, B.x1 - 0.5, mz, B.zb, my, my + B.mid, red);
  block(out, cx - 1.5, cx + 1.5, mz - 0.05, mz, my + 0.35, my + B.mid - 0.3, hex(B.gold));
  for (const double s : {-1.0, 1.0}) prism(out, cx + s * hw * 0.62, mz - 0.03, my + B.mid / 2 - 0.02, my + B.mid / 2 + 0.02, 0.5, 14, hex(B.gold), 0, 0.5, true, 0);
  block(out, B.x0 + 0.35, B.x1 - 0.35, mz - 0.1, B.zb, my + B.mid, my + B.mid + 0.2, hex(B.white));
  const double ty = my + B.mid + 0.2;
  block(out, cx - B.topHw, cx + B.topHw, mz + 0.8, B.zb - 0.3, ty, ty + B.top, red);
  roof(out, cx - B.topHw - 0.2, cx + B.topHw + 0.2, mz + 0.7, B.zb - 0.2, ty + B.top, 0.6, 1.1, 0.25, hex(B.white));
  const std::string gold = B.gold;
  if (ST_BUFFET) {
    figure(out, cx - 0.8, mz + 1.2, ty + B.top + 0.35, 1.5, gold);
    figure(out, cx + 0.8, mz + 1.2, ty + B.top + 0.35, 1.5, gold);
  }
  for (const double s : {-1.0, 1.0}) {
    block(out, cx + s * (B.topHw + 1.1) - 0.55, cx + s * (B.topHw + 1.1) + 0.55, mz + 0.3, mz + 1.0, ty, ty + 0.5, hex(B.gold));
    block(out, cx + s * (B.x1 - B.x0 - 1.2) / 2 - 0.5, cx + s * (B.x1 - B.x0 - 1.2) / 2 + 0.5, mz + 0.3, mz + 1.2, ty - 0.1, ty + 0.65, hex(B.gold));
    block(out, cx + s * (hw + 0.1) - 0.2, cx + s * (hw + 0.1) + 0.2, B.zf, B.zb - 0.5, g + 0.7, g + B.low + 1.6, hex(B.white));
  }
}

}  // namespace geo
