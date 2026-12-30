// landmarks/paris/versailles/minor/parterre-basins.ts — the basins of the terraces round the chateau's garden front: the Parterre d'Eau's
// Midi and Nord basins (copings, pedestals for the river gods and groups, the flat sand terrace), the Couronnes curbs, and the Point du Jour
// and Soir fountains. `// parterre-basins.ts:N` tags. Bronzes are the plain stand-ins (CFG.standin); the attached Modly models are not drawn.
#pragma once
#include <algorithm>
#include <cmath>
#include <set>
#include <string>
#include <utility>
#include <vector>

#include "../js_atrig.hpp"
#include "../js_trig.hpp"
#include "../jsnum.hpp"
#include "column.hpp"
#include "fit.hpp"
#include "kit.hpp"
#include "models.hpp"
#include "parts.hpp"

namespace geo {

namespace parterre_ts {

// parterre-basins.ts:26-57 CFG (only the constants the drawn builders read)
struct Coping { double w, h, lip, lipH, drop; };
struct PedKind { double hl, hd, h; };
constexpr Coping COPING{2.3, 0.5, 0.3, 0.1, 0.35};
constexpr Coping CURB{0.7, 0.35, 0.2, 0.06, 0.35};
constexpr PedKind RIVER{1.45, 0.7, 0.53};
constexpr PedKind GROUP{0.8, 0.8, 0.58};
constexpr PedKind BEAST{1.1, 0.75, 0.73};
constexpr double CAP = 0.12, PLINTH = 0.1, CLEAR = 0.3;
constexpr int CROWN_N = 3;
constexpr double CROWN_AT = 0.5, CROWN_R = 1.3, CROWN_H = 0.1, CROWN_UP = 1.3;
constexpr bool CROWN_MODEL = true;
constexpr bool STANDIN = true;
constexpr double SAND_MARGIN = 12, SAND_LIFT = 0.42, SAND_SKIRT = 0.4;
constexpr double CFG_Y = 0;

// parterre-basins.ts:24-40 the works whose attached model stands on its pedestal (no stand-in drawn there)
inline bool modelledHas(const std::string& n) {
  static const std::set<std::string> S = {
      "La Dordogne", "La Seine", "La Marne", "La Loire", "Le Loiret", "La Garonne", "Le Rhône", "La Saône",
      "Nymphe et Amour tenant une guirlande de fleurs", "Nymphe et enfant à la conque", "Nymphe et Zéphyr",
      "Limier terrassant un cerf", "Tigre terrassant un ours", "Lion terrassant un sanglier", "Lion terrassant un loup",
      "Un Amour, deux enfants et un cygne", "Un Amour tenant un oiseau et deux enfants, dont un assis", "Nymphe et enfant tenant des oiseaux",
      "Nymphe et enfant au trident", "Nymphe et jeune triton", "Un Amour tenant un oiseau et deux enfants", "Deux Amours et une fillette tenant un miroir",
      "Nymphe et Amour", "Nymphe et Amour tenant un carquois", "Un Amour tenant un flambeau et deux enfants",
      "Deux Amours et un enfant soufflant dans une conque", "Deux Amours, un enfant et deux dauphins"};
  return S.count(n) > 0;
}
// parterre-basins.ts:41 the one whose model brings its own pedestal
inline bool ownPedestalHas(const std::string& n) { return n == "Nymphe et Amour tenant une guirlande de fleurs"; }

// parterre-basins.ts:114 RIVERS (anchored prefix match)
inline bool isRiver(const std::string& n) {
  static const char* P[] = {"La Seine", "La Marne", "La Loire", "Le Loiret", "La Garonne", "La Dordogne", "Le Rh", "La Sa"};
  for (const char* p : P) if (n.rfind(p, 0) == 0) return true;
  return false;
}

// parterre-basins.ts:61 cross2
inline double cross2(const P2& a, const P2& b) { return a.x * b.z - a.z * b.x; }

// parterre-basins.ts:63-70 edgeRing: the water's edge, anticlockwise (interior on the left)
inline std::vector<P2> edgeRing(std::vector<P2> r) {
  double a = 0;
  const size_t n = r.size();
  for (size_t i = 0; i < n; i++) a += cross2(r[i], r[(i + 1) % n]);
  if (a < 0) std::reverse(r.begin(), r.end());
  return r;
}

// parterre-basins.ts:72-92 band: top faces and outer/inner faces, mitred; d0..d1 outside the ring, y1 top, y0 bottom
inline void band(MeshBuilder& out, const std::vector<P2>& ring, double d0, double d1, double y0, double y1, const Rgb& col, double tag = 0) {
  const size_t n = ring.size();
  std::vector<P2> o(n);
  for (size_t i = 0; i < n; i++) {
    const P2 p = ring[i], q = ring[(i + 1) % n];
    double ex = q.x - p.x, ez = q.z - p.z;
    const double l = jsOr1(jsHypot({ex, ez}));
    ex /= l;
    ez /= l;
    o[i] = {ez, -ex};
  }
  auto at = [&](size_t i, double d) -> P2 {
    const P2 a = o[(i + n - 1) % n], b = o[i];
    double mx = a.x + b.x, mz = a.z + b.z;
    const double l = jsOr1(jsHypot({mx, mz}));
    mx /= l;
    mz /= l;
    const double k = jsMin(2, 1 / jsMax(0.5, mx * b.x + mz * b.z));
    return {ring[i].x + mx * d * k, ring[i].z + mz * d * k};
  };
  for (size_t i = 0; i < n; i++) {
    const size_t j = (i + 1) % n;
    const P2 a0 = at(i, d0), b0 = at(j, d0), a1 = at(i, d1), b1 = at(j, d1);
    out.quad({{{a0.x, y1, a0.z}, {b0.x, y1, b0.z}, {b1.x, y1, b1.z}, {a1.x, y1, a1.z}}}, {0, 1, 0}, UVQ, col, tag);
    if (d1 > d0) {
      out.quad({{{a1.x, y0, a1.z}, {b1.x, y0, b1.z}, {b1.x, y1, b1.z}, {a1.x, y1, a1.z}}}, {o[i].x, 0, o[i].z}, UVQ, shade(col, 0.88), tag);
      out.quad({{{b0.x, y0, b0.z}, {a0.x, y0, a0.z}, {a0.x, y1, a0.z}, {b0.x, y1, b0.z}}}, {-o[i].x, 0, -o[i].z}, UVQ, shade(col, 0.8), tag);
    }
  }
}

// parterre-basins.ts:94-98 copingOf
inline void copingOf(MeshBuilder& out, const std::vector<P2>& ring, double y, const Coping& c) {
  const Rgb STONE = hex("#d9d5c9");
  const double ASH = surfaceTag("ashlar");
  band(out, ring, 0, c.w, y - c.drop, y + c.h, STONE, ASH);
  band(out, ring, 0, c.lip, y - c.drop, y + c.h + c.lipH, shade(STONE, 1.05), ASH);
}

// parterre-basins.ts:100-111 snap: the nearest point of the ring to p, with the edge's heading (for boxAlong) and its outward normal
struct Snap { double x, z, hd, ox, oz; };
inline Snap snapTo(const std::vector<P2>& ring, const P2& p) {
  double best = 1e9;
  Snap r{p.x, p.z, 0, 0, 1};
  const size_t n = ring.size();
  for (size_t i = 0; i < n; i++) {
    const P2 a = ring[i], b = ring[(i + 1) % n];
    const double dx = b.x - a.x, dz = b.z - a.z;
    const double L = jsOr1(dx * dx + dz * dz);
    const double t = jsMax(0, jsMin(1, ((p.x - a.x) * dx + (p.z - a.z) * dz) / L));
    const double qx = a.x + t * dx, qz = a.z + t * dz, d = jsHypot({p.x - qx, p.z - qz});
    if (d < best) {
      best = d;
      const double l = std::sqrt(L);
      r = Snap{qx, qz, jsAtan2(-dz, dx), dz / l, -dx / l};
    }
  }
  return r;
}

// parterre-basins.ts:113 Kind
enum class Kind { River, Group, Beast };
inline const PedKind& kindCfg(Kind k) { return k == Kind::River ? RIVER : k == Kind::Group ? GROUP : BEAST; }

// parterre-basins.ts:116-141 pedestal: plinth, die, cap and, if standin, a plain bronze mass on it
inline void pedestal(MeshBuilder& out, double x, double z, double hd, double y, Kind kind, bool standin = STANDIN) {
  const PedKind& s = kindCfg(kind);
  const Rgb STONE = hex("#d9d5c9"), B = hex("#46503f");
  const double ASH = surfaceTag("ashlar");
  boxAlong(out, x, y + 0.1, z, s.hl + PLINTH, 0.1, s.hd + PLINTH, hd, shade(STONE, 0.92), ASH);
  boxAlong(out, x, y + 0.2 + (s.h - 0.32) / 2, z, s.hl, (s.h - 0.32) / 2, s.hd, hd, STONE, ASH);
  boxAlong(out, x, y + s.h - 0.06, z, s.hl + CAP, 0.06, s.hd + CAP, hd, shade(STONE, 1.06), ASH);
  if (!standin) return;
  const double top = y + s.h, c = jsCos(hd), sn = jsSin(hd);
  // boxAlong's local +x runs along heading `hd`, so an offset u along the edge is (u cos, -u sin)
  auto along = [&](double u) -> std::pair<double, double> { return {x + u * c, z - u * sn}; };
  if (kind == Kind::River) {
    boxAlong(out, x, top + 0.2, z, 1.25, 0.2, 0.34, hd, B, 0);
    const auto [tx, tz] = along(0.6);
    boxAlong(out, tx, top + 0.55, tz, 0.4, 0.3, 0.3, hd, shade(B, 1.05), 0);
    const auto [hx, hz] = along(0.75);
    column_ts::lathe(out, hx, hz, {{0, top + 0.82}, {0.17, top + 0.9}, {0.18, top + 1.05}, {0.1, top + 1.22}, {0, top + 1.25}}, 8, shade(B, 1.1));
  } else if (kind == Kind::Group) {
    column_ts::lathe(out, x, z, {{0, top}, {0.5, top}, {0.4, top + 0.5}, {0.25, top + 0.9}, {0.18, top + 1.25}, {0, top + 1.3}}, 8, B);
  } else {
    boxAlong(out, x, top + 0.28, z, 0.85, 0.28, 0.4, hd, B, 0);
    const auto [bx, bz] = along(-0.15);
    boxAlong(out, bx, top + 0.7, bz, 0.5, 0.15, 0.32, hd, shade(B, 1.08), 0);
    const auto [h2x, h2z] = along(0.7);
    column_ts::lathe(out, h2x, h2z, {{0, top + 0.5}, {0.2, top + 0.6}, {0.2, top + 0.9}, {0.08, top + 1.0}, {0, top + 1.0}}, 7, shade(B, 1.1));
  }
}

// parterre-basins.ts:150 pts: a [x, z, name] entry (world metres, the OSM artwork node)
struct Pt { double x, z; std::string name; };
// parterre-basins.ts:206-211 (and the bounding-box centres of each ring, the entry's lat/lon)
constexpr P2 MIDI_BB{-577.9, 50.2}, NORD_BB{-554.2, 107.5};

// parterre-basins.ts:179-191 pedestalsOf: where each pedestal stands in the entry's frame, and its kind
struct PedSpot { std::string name; double x, z, hd; Kind kind; };
inline std::vector<PedSpot> pedestalsOf(const std::vector<P2>& own, const P2& bb, const std::vector<Pt>& pts, bool beasts) {
  const std::vector<P2> ring = edgeRing(own);
  std::vector<PedSpot> res;
  for (const Pt& pt : pts) {
    const Snap s = snapTo(ring, {pt.x - bb.x, pt.z - bb.z});
    // the pedestal stands on the coping, its long side along the edge, centred half the coping's width out
    const Kind kind = beasts ? Kind::Beast : isRiver(pt.name) ? Kind::River : Kind::Group;
    const double d = CLEAR + kindCfg(kind).hd + PLINTH;
    res.push_back({pt.name, s.x + s.ox * d, s.z + s.oz * d, s.hd, kind});
  }
  return res;
}

// parterre-basins.ts:151-156 sandPoints: the terrace's outline before the hull, every water-edge point ringed at the margin
inline std::vector<P2> sandPoints(const std::vector<P2>& a, const std::vector<P2>& b) {
  const double m = SAND_MARGIN;
  std::vector<P2> pts;
  std::vector<P2> both = a;
  both.insert(both.end(), b.begin(), b.end());
  for (const P2& q : both)
    for (int k = 0; k < 16; k++) pts.push_back({q.x + jsCos(((double)k / 16) * M_PI * 2) * m, q.z + jsSin(((double)k / 16) * M_PI * 2) * m});
  return pts;
}

// parterre-basins.ts:157-178 sandTerrace: the flat sand round the two basins: the hull of both, grown by SAND_MARGIN, the water cut out
inline void sandTerrace(MeshBuilder& out, const Fit& fit, const std::vector<P2>& a, const std::vector<P2>& b) {
  std::vector<P2> pts = sandPoints(a, b);
  std::sort(pts.begin(), pts.end(), [](const P2& p, const P2& q) { return p.x != q.x ? p.x < q.x : p.z < q.z; });
  auto side = [](const P2& o, const P2& p, const P2& q) { return (p.x - o.x) * (q.z - o.z) - (p.z - o.z) * (q.x - o.x); };
  std::vector<P2> lo, hi;
  for (const P2& p : pts) {
    while (lo.size() > 1 && side(lo[lo.size() - 2], lo[lo.size() - 1], p) <= 0) lo.pop_back();
    lo.push_back(p);
  }
  for (size_t k = pts.size(); k-- > 0;) {
    const P2& p = pts[k];
    while (hi.size() > 1 && side(hi[hi.size() - 2], hi[hi.size() - 1], p) <= 0) hi.pop_back();
    hi.push_back(p);
  }
  std::vector<P2> hull(lo.begin(), lo.end() - 1);
  hull.insert(hull.end(), hi.begin(), hi.end() - 1);
  // (at the basin's grade, lifted clear of the ground layers' depth offset, and under the coping's top)
  const double y = fit.grade.value_or(0) + CFG_Y;
  const Rgb c = hex("#a38f66");
  const std::vector<Ring> rings = {hull, edgeRing(a), edgeRing(b)};
  capPolygonWithHoles(out, rings, y + SAND_LIFT, c, surfaceTag("concrete"), 4, 12);
  // (its edge: a face down into the ground all round, so the lift reads as the terrace's rim)
  const size_t hn = hull.size();
  for (size_t i = 0; i < hn; i++) {
    const P2 p = hull[i], q = hull[(i + 1) % hn];
    const double l = jsOr1(jsHypot({q.x - p.x, q.z - p.z}));
    auto v = [](const P2& r, double h) -> V3 { return {r.x, h, r.z}; };
    out.quad({{v(p, y - SAND_SKIRT), v(q, y - SAND_SKIRT), v(q, y + SAND_LIFT), v(p, y + SAND_LIFT)}}, {(q.z - p.z) / l, 0, -(q.x - p.x) / l}, UVQ,
             shade(c, 0.85), surfaceTag("concrete"));
  }
}

// parterre-basins.ts:143-149 parterreBasin: a coping and pedestals at the given world points
inline void parterreBasin(MeshBuilder& out, const Fit& fit, const std::vector<P2>& own, const P2& bb, const std::vector<Pt>& pts, bool beasts,
                          const Coping& c = COPING) {
  const double y = fit.grade.value_or(0) + CFG_Y;
  copingOf(out, edgeRing(own), y, c);
  for (const PedSpot& p : pedestalsOf(own, bb, pts, beasts))
    if (!ownPedestalHas(p.name)) pedestal(out, p.x, p.z, p.hd, y + c.h, p.kind, STANDIN && !modelledHas(p.name));
}

}  // namespace parterre_ts

// parterre-basins.ts:193-204 the water's edges (OSM, metres from each one's bounding-box centre) and the entries
namespace parterre_ts {
inline const std::vector<P2> MIDI_RING = {{-19.4, 27.4}, {-3.6, 21.1}, {-1.2, 20.1}, {14.7, 13.8}, {17.1, 12.9}, {33.1, 6.5}, {32.2, 3.7},
    {34.1, 3.1}, {36.3, 1.6}, {37.9, -0.2}, {38.8, -1.9}, {39.3, -3.6}, {39.3, -4.8}, {42.1, -6.0}, {41.5, -7.2}, {35.0, -23.3}, {34.5, -24.5},
    {31.8, -23.5}, {30.4, -24.5}, {28.4, -25.5}, {26.9, -25.8}, {24.8, -25.9}, {22.7, -25.6}, {20.4, -24.8}, {19.5, -27.4}, {3.4, -20.9},
    {1.0, -20.0}, {-14.9, -13.6}, {-17.2, -12.7}, {-33.1, -6.3}, {-32.1, -3.6}, {-33.6, -3.1}, {-35.5, -2.1}, {-37.0, -0.9}, {-38.3, 0.9},
    {-39.1, 2.9}, {-39.5, 5.0}, {-42.1, 5.9}, {-41.5, 7.2}, {-35.0, 23.4}, {-34.6, 24.6}, {-31.9, 23.5}, {-31.0, 24.2}, {-29.1, 25.1},
    {-27.2, 25.7}, {-24.8, 26.0}, {-22.8, 25.6}, {-20.4, 24.7}};
inline const std::vector<P2> NORD_RING = {{-20.0, 27.4}, {-21.2, 24.6}, {-23.5, 25.5}, {-25.5, 26.0}, {-27.6, 25.8}, {-29.5, 25.4},
    {-30.5, 24.7}, {-32.0, 23.4}, {-34.8, 24.6}, {-42.5, 5.3}, {-40.0, 4.5}, {-39.5, 2.4}, {-38.8, 0.7}, {-37.6, -0.8}, {-36.1, -2.1},
    {-34.5, -3.1}, {-32.5, -3.8}, {-33.5, -6.6}, {19.6, -27.4}, {20.8, -25.2}, {22.4, -25.9}, {23.9, -26.4}, {25.6, -26.4}, {27.5, -26.3},
    {28.9, -25.9}, {30.5, -25.0}, {32.0, -23.9}, {34.5, -25.2}, {42.4, -6.2}, {39.8, -5.3}, {39.2, -3.5}, {38.6, -1.6}, {37.1, 0.3},
    {36.0, 1.4}, {34.2, 2.6}, {32.1, 3.4}, {33.1, 6.0}};
inline const std::vector<P2> PDJ_RING = {{-4.6, 8.2}, {7.0, 3.3}, {5.6, -0.1}, {6.5, -0.5}, {7.1, 1.3}, {9.5, 0.3}, {6.2, -7.5}, {4.2, -6.7},
    {5.0, -4.9}, {4.0, -4.5}, {2.5, -8.2}, {-9.5, -3.3}};
inline const std::vector<P2> SOIR_RING = {{-4.8, 8.2}, {6.9, 3.3}, {5.5, -0.1}, {6.4, -0.5}, {7.1, 1.2}, {9.4, 0.3}, {6.1, -7.5}, {4.1, -6.7},
    {4.9, -4.9}, {4.0, -4.5}, {2.4, -8.2}, {-9.5, -3.3}};
inline const std::vector<P2> CROWN_E_RING = {{-6.4, 4.7}, {-4.6, 6.5}, {-2.4, 7.6}, {0.1, 7.9}, {2.6, 7.5}, {4.9, 6.3}, {6.6, 4.4}, {7.6, 2.1},
    {7.9, -0.4}, {7.4, -2.9}, {6.1, -5.0}, {4.2, -6.6}, {2.1, -7.6}, {-0.4, -7.9}, {-2.8, -7.4}, {-4.9, -6.2}, {-6.6, -4.4}, {-7.6, -2.2},
    {-7.9, 0.2}, {-7.6, 2.6}};
inline const std::vector<P2> CROWN_W_RING = {{-2.8, 7.1}, {-0.1, 7.6}, {2.6, 7.2}, {4.9, 5.9}, {6.5, 4.0}, {7.4, 2.0}, {7.7, -0.4}, {7.0, -3.3},
    {5.7, -5.3}, {3.8, -6.8}, {1.4, -7.6}, {-1.3, -7.6}, {-3.2, -7.0}, {-5.8, -5.1}, {-7.1, -2.9}, {-7.7, -0.5}, {-7.3, 2.4}, {-6.3, 4.3},
    {-4.4, 6.2}};
inline const std::vector<Pt> MIDI = {{-561.9, 64.2, "Nymphe et jeune triton"}, {-620.9, 55.7, "Nymphe et enfant au trident"},
    {-544.0, 57.0, "Deux Amours et une fillette tenant un miroir"}, {-613.0, 75.5, "La Loire"}, {-558.0, 21.8, "Deux Amours, un enfant et deux dauphins"},
    {-594.4, 36.3, "Nymphe et Zéphyr"}, {-576.0, 29.0, "Nymphe et Amour"}, {-611.7, 43.3, "Un Amour tenant un oiseau et deux enfants, dont un assis"},
    {-535.2, 44.8, "Le Rhône"}, {-543.1, 24.7, "La Saône"}, {-597.6, 78.6, "Trois enfants tenant une guirlande"},
    {-579.9, 71.5, "Nymphe et Amour tenant un carquois"}};
inline const std::vector<Pt> NORD = {{-511.5, 101.3, "La Garonne"}, {-519.3, 82.4, "La Dordogne"}, {-597.1, 114.0, "La Marne"},
    {-589.7, 132.6, "La Seine"}, {-534.7, 79.3, "Un Amour tenant un oiseau et deux enfants"}, {-552.2, 86.4, "Nymphe et enfant tenant des oiseaux"},
    {-588.7, 101.0, "Un Amour tenant un flambeau et deux enfants"}, {-520.6, 114.3, "Deux Amours et un enfant soufflant dans une conque"},
    {-538.4, 121.4, "Nymphe et enfant à la conque"}, {-574.2, 135.7, "Un Amour, deux enfants et un cygne"}, {-557.6, 129.0, "Le Loiret"},
    {-570.6, 93.5, "Nymphe et Amour tenant une guirlande de fleurs"}};
inline const std::vector<Pt> POINT_DU_JOUR = {{-635.1, 23.8, "Tigre terrassant un ours"}, {-633.0, 29.7, "Limier terrassant un cerf"}};
inline const std::vector<Pt> SOIR = {{-580.5, 160.8, "Lion terrassant un sanglier"}, {-578.3, 166.4, "Lion terrassant un loup"}};

// parterre-basins.ts:150 NORD_IN_MIDI: the north basin's ring in the Midi's frame
inline std::vector<P2> nordInMidi() {
  std::vector<P2> r;
  for (const P2& p : NORD_RING) r.push_back({p.x + NORD_BB.x - MIDI_BB.x, p.z + NORD_BB.z - MIDI_BB.z});
  return r;
}
// parterre-basins.ts:219-232 crowns: a curb round the water, plinths in it for the tritons and sirens with crowns
inline void crowns(MeshBuilder& out, const Fit& fit, const std::vector<P2>& own) {
  const double y = fit.grade.value_or(0) + CFG_Y;
  const std::vector<P2> ring = edgeRing(own);
  copingOf(out, ring, y, CURB);
  double sx = 0, sz = 0;
  for (const P2& p : ring) { sx += p.x; sz += p.z; }
  const double cx = sx / ring.size(), cz = sz / ring.size();
  double sr = 0;
  for (const P2& p : ring) sr += jsHypot({p.x - cx, p.z - cz});
  const double R = sr / ring.size();
  const Rgb STONE = hex("#d9d5c9"), B = hex("#46503f");
  for (int i = 0; i < CROWN_N; i++) {
    const double a = ((double)i / CROWN_N) * M_PI * 2 + 0.5;
    const double x = cx + jsSin(a) * R * CROWN_AT, z = cz + jsCos(a) * R * CROWN_AT;
    column_ts::lathe(out, x, z, {{0, y - 0.6}, {CROWN_R, y - 0.6}, {CROWN_R, y + CROWN_H}, {CROWN_R * 0.8, y + CROWN_H + 0.05}, {0, y + CROWN_H + 0.05}}, 10,
          shade(STONE, 0.9));
    if (STANDIN && !CROWN_MODEL)
      column_ts::lathe(out, x, z, {{0, y + CROWN_H}, {0.55, y + CROWN_H}, {0.4, y + CROWN_H + CROWN_UP * 0.4}, {0.28, y + CROWN_H + CROWN_UP * 0.8},
                        {0.18, y + CROWN_H + CROWN_UP}, {0, y + CROWN_H + CROWN_UP + 0.05}}, 8, B);
  }
}

}  // namespace parterre_ts

// parterre-basins.ts:206-208 Parterre d'Eau, south basin (Bassin du Midi)
inline void versaillesParterreMidi(MeshBuilder& out, const Fit& fit) {
  using namespace parterre_ts;
  parterreBasin(out, fit, MIDI_RING, MIDI_BB, MIDI, false);
  sandTerrace(out, fit, MIDI_RING, nordInMidi());
}

// parterre-basins.ts:212-213 Parterre d'Eau, north basin (Bassin du Nord)
inline void versaillesParterreNord(MeshBuilder& out, const Fit& fit) {
  using namespace parterre_ts;
  parterreBasin(out, fit, NORD_RING, NORD_BB, NORD, false);
}

// parterre-basins.ts:214-215 Fontaine du Point du Jour: coping and the tiger and hound groups
inline void versaillesPointDuJour(MeshBuilder& out, const Fit& fit) {
  using namespace parterre_ts;
  parterreBasin(out, fit, PDJ_RING, P2{-639.2, 29.7}, POINT_DU_JOUR, true);
}

// parterre-basins.ts:216-217 Fontaine du Soir: coping and the two lion groups
inline void versaillesFontaineDuSoir(MeshBuilder& out, const Fit& fit) {
  using namespace parterre_ts;
  parterreBasin(out, fit, SOIR_RING, P2{-584.5, 166.3}, SOIR, true);
}

// parterre-basins.ts:233 the east Bassin des Couronnes
inline void versaillesCouronnes(MeshBuilder& out, const Fit& fit) { parterre_ts::crowns(out, fit, parterre_ts::CROWN_E_RING); }

// parterre-basins.ts:235-236 the west Bassin des Couronnes
inline void versaillesCouronnesOuest(MeshBuilder& out, const Fit& fit) { parterre_ts::crowns(out, fit, parterre_ts::CROWN_W_RING); }

}  // namespace geo
