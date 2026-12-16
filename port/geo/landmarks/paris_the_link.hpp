// paris/defense-famous/theLink.ts — THE LINK (Arche and Seine towers, La Defense), WHOLE FILE. Line-by-line; `// theLink.ts:N` tags.
// Uses enframe (registerRing, tools: prism/wall/cap), kit.hpp hex, jsnum.hpp. Hgt takes the (e, n) -> h functions, std::nullopt is TS `null`.
#pragma once
#include <optional>
#include <string>
#include <vector>
#include "fit.hpp"
#include "kit.hpp"
#include "mesh_builder.hpp"
#include "paris_museums_enframe.hpp"

namespace geo {

namespace the_link_ts {  // theLink.ts's file-local constants and helpers
using EN = enframe::EN;

// theLink.ts:16 tunables
inline const char* LK_GLASS = "#a7b8c3";       // pale silver sky-reflecting glass
inline const char* LK_GAP_GLASS = "#7f909b";   // the inner faces, in shade across the gap
inline const char* LK_BAND = "#e2e5e3";        // the white floor band
inline const char* LK_LINK = "#eceeea";        // the link floors' white slab edges
inline const char* LK_LINK_GLASS = "#7d8f99";  // glazing between link slabs
inline const char* LK_LOBBY = "#5a6b74";
inline const char* LK_ROOF = "#9aa3a8";
inline const double LK_ARCHE_H = 242;
inline const double LK_SEINE_H = 178;
inline const double LK_FLOOR = 4.2;            // storey height: the band rhythm
inline const double LK_BAND_H = 0.35;
inline const double LK_BAND_OUT = 0.25;
inline const double LK_LOBBY_H = 9;
inline const double LK_LINK_EVERY = 2;         // storeys per link
inline const double LK_LINK_SLAB = 1.3;        // slab-edge thickness
inline const double LK_CROWN_DROP = 7;         // the Arche's roof falls this much toward its east end
inline const double LK_CHAMFER = 3;            // the blades' corners cut
// plan: u along the blades (east-north-east), v across them (north-north-west)
inline const EN LK_U = {0.95, 0.32};
inline const EN LK_V = {-0.32, 0.95};

// theLink.ts:27 a blade's extent in (u, v)
struct LkBox { double u0, u1, v0, v1; };
inline const LkBox LK_ARCHE = {-55, 14, 7, 35};
inline const LkBox LK_SEINE = {-4, 50, -37, -9};
inline const LkBox LK_LINKS = {-2, 13, 0, 0};  // the overlap the links bridge (u0, u1 only)
// theLink.ts:32 the OSM ring (east, north), for registration
inline const std::vector<EN> OSM_RING = {{9, 22}, {-20, 36}, {-22, 36}, {-36, 32}, {-38, 30}, {-46, 18}, {-54, 0}, {-55, -4}, {-55, -6}, {-53, -8}, {-41, -14}, {-38, -14}, {-30, -13}, {-9, -28}, {-9, -29}, {3, -36}, {6, -37}, {9, -37}, {54, -22}, {56, -20}, {57, -19}, {56, -15}, {52, -2}, {51, 0}, {44, 3}, {41, 5}, {39, 5}, {17, -3}, {11, 20}};

// theLink.ts:35
inline EN en(double u, double v) { return {LK_U[0] * u + LK_V[0] * v, LK_U[1] * u + LK_V[1] * v}; }
// theLink.ts:36
inline std::vector<EN> plan(const LkBox& b, double grow = 0, double c = LK_CHAMFER) {
  const double u0 = b.u0 - grow, u1 = b.u1 + grow, v0 = b.v0 - grow, v1 = b.v1 + grow;
  return {en(u0 + c, v0), en(u1 - c, v0), en(u1, v0 + c), en(u1, v1 - c), en(u1 - c, v1), en(u0 + c, v1), en(u0, v1 - c), en(u0, v0 + c)};
}
}  // namespace the_link_ts

// theLink.ts:41 — export function theLink(out, fit)
inline void theLink(MeshBuilder& out, const Fit& fit) {
  using namespace the_link_ts;
  const enframe::Frame F = enframe::registerRing(OSM_RING, fit);  // theLink.ts:42
  enframe::Tools T = enframe::tools(out, F);                      // theLink.ts:43
  const Rgb glass = hex(LK_GLASS), band = hex(LK_BAND), roof = hex(LK_ROOF);  // theLink.ts:44
  const double scale = (fit.height > 200 && fit.height < 260) ? fit.height / LK_ARCHE_H : 1;  // theLink.ts:45
  const double HA = LK_ARCHE_H * scale, HS = LK_SEINE_H * scale;  // theLink.ts:46

  // theLink.ts:48 one blade; innerIsV0 is TS innerSide === 'v0'
  auto blade = [&](const LkBox& b, double H, double drop, bool innerIsV0) {
    const std::vector<EN> r = plan(b);  // theLink.ts:49
    auto top = [&](double e, double n) -> double {  // theLink.ts:50
      const double u = e * LK_U[0] + n * LK_U[1];
      return H - drop * (u - b.u0) / (b.u1 - b.u0);
    };
    // theLink.ts:55 lobby, inset and darker
    T.prism(plan(b, -1.2), 0, LK_LOBBY_H, hex(LK_LOBBY), std::nullopt);
    // theLink.ts:57 shaft: walls per face, the face toward the gap in shade
    for (size_t i = 0; i < r.size(); i++) {
      const EN a = r[i], c = r[(i + 1) % r.size()];
      const double mu = ((a[0] + c[0]) / 2) * LK_V[0] + ((a[1] + c[1]) / 2) * LK_V[1];  // theLink.ts:59
      const bool inner = innerIsV0 ? mu < b.v0 + 1 : mu > b.v1 - 1;  // theLink.ts:60
      T.wall(a, c, LK_LOBBY_H, top, inner ? hex(LK_GAP_GLASS) : glass);  // theLink.ts:61
    }
    // theLink.ts:64 roof: sloped fan (convex plan) and a white parapet line
    T.prism(plan(b, -0.6), [&](double e, double n) { return top(e, n) - 0.5; }, [&](double e, double n) { return top(e, n) + 1.2; }, band, roof);
    // theLink.ts:66 floor bands
    const std::vector<EN> rb = plan(b, LK_BAND_OUT, LK_CHAMFER + LK_BAND_OUT * 0.4);
    const double lowest = H - drop;
    for (double y = LK_LOBBY_H; y + LK_BAND_H < lowest - 1; y += LK_FLOOR) T.prism(rb, y, y + LK_BAND_H, band, std::nullopt);  // theLink.ts:69
  };
  blade(LK_ARCHE, HA, LK_CROWN_DROP, true);  // theLink.ts:71
  blade(LK_SEINE, HS, 0, false);             // theLink.ts:72

  // theLink.ts:74 the links: a white slab every two storeys spanning the gap, glazing set back between them
  const double g0 = LK_SEINE.v1 - 0.5, g1 = LK_ARCHE.v0 + 0.5;  // theLink.ts:75
  const std::vector<EN> linkPlan = {en(LK_LINKS.u0, g0), en(LK_LINKS.u1, g0), en(LK_LINKS.u1, g1), en(LK_LINKS.u0, g1)};  // theLink.ts:76
  const std::vector<EN> glassPlan = {en(LK_LINKS.u0 + 1, g0), en(LK_LINKS.u1 - 1, g0), en(LK_LINKS.u1 - 1, g1), en(LK_LINKS.u0 + 1, g1)};  // theLink.ts:77
  const double step = LK_FLOOR * LK_LINK_EVERY;  // theLink.ts:78
  T.prism(glassPlan, LK_LOBBY_H, HS - 2, hex(LK_LINK_GLASS), std::nullopt);  // theLink.ts:79
  for (double y = LK_LOBBY_H + step; y < HS - 1; y += step) T.prism(linkPlan, y, y + LK_LINK_SLAB, hex(LK_LINK), hex(LK_LINK));  // theLink.ts:80
  T.cap(linkPlan, HS - 0.5, roof);  // theLink.ts:81
}

}  // namespace geo
