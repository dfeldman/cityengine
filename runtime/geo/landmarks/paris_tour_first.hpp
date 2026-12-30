// paris/defense-famous/tourFirst.ts — TOUR FIRST (La Defense), WHOLE FILE. Line-by-line; `// tourFirst.ts:N` tags.
// Uses enframe (registerRing, Tools), tower.hpp faceBand/TowerFace, jsnum.hpp (jsHypot, jsMax, jsMin).
#pragma once
#include <algorithm>
#include <cmath>
#include <vector>
#include "fit.hpp"
#include "jsnum.hpp"
#include "kit.hpp"
#include "mesh_builder.hpp"
#include "models.hpp"
#include "paris_museums_enframe.hpp"
#include "tower.hpp"

namespace geo {

namespace tour_first_ts {  // tourFirst.ts's file-local tunables and rings
// tourFirst.ts:21
inline const Rgb GLASS = hex("#a9bfcb");
// tourFirst.ts:22
inline const Rgb MULLION = hex("#e4e9ec");
// tourFirst.ts:23
inline const Rgb SCREEN = hex("#cfdde4");
// tourFirst.ts:24
inline const Rgb ATRIUM_GLASS = hex("#a9bcc6");
// tourFirst.ts:25
inline const Rgb ROOF = hex("#c4c9cb");
// tourFirst.ts:26
inline const double ATRIUM_H = 16;
// tourFirst.ts:27
inline const double SCREEN_H = 25;
// tourFirst.ts:28
inline const double PITCH = 1.35;
// tourFirst.ts:29
inline const double FLOOR = 4.2;
// tourFirst.ts:30
inline TowerFace face_curtain() {
  TowerFace f;
  f.kind = FaceKind::curtain;
  f.wall = MULLION;
  f.glass = GLASS;
  f.floor = FLOOR;
  f.pitch = PITCH;
  f.solid = 0.1;
  f.depth = 0.12;
  f.material = "metal";
  return f;
}

// tourFirst.ts:33 — (x east, z SOUTH as read off osmium) -> east/north
inline std::vector<enframe::EN> en(const std::vector<double>& a) {
  std::vector<enframe::EN> r;
  for (size_t i = 0; i + 1 < a.size(); i += 2) r.push_back({a[i], -a[i + 1]});
  return r;
}

// tourFirst.ts:35
inline const std::vector<enframe::EN> OUTLINE = en({30.2, -21.0, -11.8, -41.3, -25.6, -30.0, -30.6, -25.4, -33.6, -17.6, -34.5, -14.4, -32.1, -6.9, -29.2, -1.7, -26.3, 2.4, -24.1, 11.1, -22.0, 18.3, -19.3, 24.5, -13.6, 30.6, -5.7, 34.3, 1.6, 37.8, 10.1, 41.8, 13.4, 34.9, 28.5, 3.3, 29.1, -0.7, 40.5, -1.6, 41.8, -3.4, 41.6, -11.1, 40.5, -19.5, 39.0, -20.8});
// tourFirst.ts:36
inline const enframe::EN CORE = {7, -1.5};
// tourFirst.ts:37
struct Wing { std::vector<enframe::EN> ring; double top; };
// tourFirst.ts:38
inline const std::vector<Wing> WINGS = {
    // tourFirst.ts:40 north-west, the tallest
    {en({-25.5, -20.0, -2.7, 13.5, 1.4, 18.3, 2.8, 17.6, 11.2, -0.3, 9.2, -3.0, -0.8, -17.8, -9.5, -30.6, -11.1, -30.9, -18.4, -26.6, -25.0, -21.4}), 231},
    // tourFirst.ts:42 east
    {en({-0.8, -17.8, 9.2, -3.0, 11.2, -0.3, 10.9, 0.8, 40.5, -1.6, 41.6, -3.0, 41.6, -11.1, 41.0, -16.0, 40.3, -20.0, 39.0, -20.8, 14.1, -18.9}), 190},
    // tourFirst.ts:44 south
    {en({-2.7, 13.5, 1.4, 18.3, 2.8, 17.6, 10.9, 0.8, 25.3, -0.4, 8.0, 35.6, 6.5, 36.4, 5.6, 36.2, -1.4, 33.3, -8.7, 29.2, -9.4, 27.5}), 170},
};
// tourFirst.ts:48 thin glass blades standing proud of the wing ends and the core (lo, hi)
struct Blade { std::vector<enframe::EN> ring; double lo; double hi; };
inline const std::vector<Blade> BLADES = {
    {en({0.3, 17.8, -25.2, -19.5, -25.5, -20.0, -2.7, 13.5}), 180, 234},
    {en({0.3, 17.8, 2.7, 17.6, 11.1, 0.1, 9.4, -2.9, 9.8, -2.6, 11.2, 0.1, 2.8, 17.9}), 225, 244},
    {en({14.1, -18.9, 39.0, -20.8, 40.5, -19.5, 41.8, -3.4, 40.5, -1.6, 25.3, -0.4, 25.3, -0.7, 41.4, -3.0, 40.3, -19.6, 14.1, -18.7}), 165, 183},
    {en({24.4, 1.4, 8.0, 35.6, 6.5, 36.4, -1.4, 33.3, -9.4, 27.5, -3.0, 14.1, -2.8, 14.2, -9.2, 27.6, -1.3, 33.0, 6.5, 36.1, 7.9, 35.4, 24.1, 1.3}), 145, 173},
};
// tourFirst.ts:55
inline const std::vector<enframe::EN> CROWN = en({7.5, -2.1, 5.1, 3.3, 5.0, 4.7, 6.0, 6.2, 7.5, 6.2, 8.8, 5.1, 10.9, 0.8, 11.2, -0.3, 9.8, -2.7});
}  // namespace tour_first_ts

// tourFirst.ts:57 — export function tourFirst(out, fit)
inline void tourFirst(MeshBuilder& out, const Fit& fit) {
  using namespace tour_first_ts;
  const enframe::Frame F = enframe::registerRing(OUTLINE, fit);  // tourFirst.ts:58
  enframe::Tools T = enframe::tools(out, F);                      // tourFirst.ts:59
  const double y0 = F.y0;                                         // tourFirst.ts:60

  // tourFirst.ts:62 an east/north ring -> local, anticlockwise for faceBand (outward normals)
  auto local = [&](const std::vector<enframe::EN>& r) -> Ring {
    Ring l;
    for (const auto& en_ : r) l.push_back(F.xz(en_[0], en_[1]));
    double A = 0;
    for (size_t i = 0; i < l.size(); i++) {
      const P2& p = l[i];
      const P2& q = l[(i + 1) % l.size()];
      A += p.x * q.z - q.x * p.z;
    }
    if (A > 0) return l;
    std::reverse(l.begin(), l.end());
    return l;
  };

  // tourFirst.ts:70 the atrium base: the whole outline in glass, a tall hall, a pale lid
  TowerFace atrium;
  atrium.kind = FaceKind::fins;
  atrium.wall = MULLION;
  atrium.glass = ATRIUM_GLASS;
  atrium.floor = ATRIUM_H / 2;
  atrium.pitch = 2.4;
  atrium.solid = 0.1;
  atrium.depth = 0.25;
  atrium.continuous = true;
  atrium.material = "metal";
  faceBand(out, local(OUTLINE), y0, y0 + ATRIUM_H, atrium);  // tourFirst.ts:71
  T.cap(OUTLINE, ATRIUM_H, ROOF);                            // tourFirst.ts:72

  for (const Wing& w : WINGS) {  // tourFirst.ts:74
    const double body = w.top - SCREEN_H;
    faceBand(out, local(w.ring), y0 + ATRIUM_H, y0 + body, face_curtain());  // tourFirst.ts:75
    // tourFirst.ts:76 the crown screen, sloping up from the wing tip to the core
    double far = 0;
    for (const auto& ne : w.ring) far = jsMax(far, jsHypot({ne[0] - CORE[0], ne[1] - CORE[1]}));
    const double bodyH = body;
    auto hi = [bodyH, far](double e, double n) -> double {
      return bodyH + SCREEN_H * (1 - 0.85 * jsMin(1, jsHypot({e - CORE[0], n - CORE[1]}) / far));
    };
    T.prism(w.ring, body, enframe::Hgt(hi), SCREEN, std::nullopt);  // tourFirst.ts:78
    // tourFirst.ts:80 its upper rim's white edge and a darker plant floor at the body's top
    T.cap(w.ring, body + 0.5, ROOF);
    TowerFace rim;
    rim.kind = FaceKind::blank;
    rim.wall = MULLION;
    rim.material = "metal";
    faceBand(out, local(w.ring), y0 + body - 1.2, y0 + body, rim);  // tourFirst.ts:82
  }
  for (const Blade& b : BLADES) T.prism(b.ring, b.lo, b.hi, GLASS, ROOF);  // tourFirst.ts:85

  // tourFirst.ts:86 the core crown and the mast
  T.prism(CROWN, 206, 240, SCREEN, ROOF);
  std::vector<enframe::EN> crownIn;
  for (const auto& ne : CROWN) crownIn.push_back({CORE[0] + (ne[0] - CORE[0]) * 0.55, CORE[1] + (ne[1] - CORE[1]) * 0.55});
  T.prism(crownIn, 240, 250, MULLION, ROOF);
  T.beam({CORE[0], CORE[1], 250}, {CORE[0], CORE[1], 259}, 0.35, MULLION);  // tourFirst.ts:88
}

}  // namespace geo
