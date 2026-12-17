// landmarks/paris/versailles/communs.ts (+ dependances-plan.ts) — the château's dependencies and the town's two churches: Ailes des Ministres, Grand
// Commun, Réservoirs, the eleven OSM-planned dependances, Montansier, Saint-Louis and Notre-Dame. Line-by-line port, `// communs.ts:N` tags.
// NOT ported: versaillesOrangerie (its side galleries are cut with polygon-clipping's difference(), an unported library; escalated).
// File-local names live in geo::communs_ts.
#pragma once
#include <algorithm>
#include <array>
#include <cmath>
#include <map>
#include <optional>
#include <string>
#include <vector>

#include "../jsnum.hpp"
#include "../js_trig.hpp"
#include "church.hpp"
#include "fit.hpp"
#include "kit.hpp"
#include "models.hpp"
#include "paris_museums_enframe.hpp"
#include "paris_palaces_common.hpp"

namespace geo {
namespace communs_ts {

// dependances-plan.ts:6 PLANS (east/north metres from each outline centroid; ring 0 the outline, the rest courts)
inline const std::map<std::string, std::vector<std::vector<std::array<double, 2>>>>& PLANS() {
  static const std::map<std::string, std::vector<std::vector<std::array<double, 2>>>> M = {
  {"way/55697735", {{{-10.5,-13.6},{-7.2,-14.4},{2.4,-16.8},{2.5,-16.7},{5.2,-5.8},{11.6,19.6},{10.4,19.9},{-1.4,22.9},{-2.5,18.4}}}},
  {"way/74622120", {{{-30.7,-5.5},{-21.2,-10.7},{-9.2,-13.3},{-7.6,-13.5},{-4.9,-17},{1.7,-12.9},{5.5,-17.7},{13.4,-11.2},{13.7,-11.3},{20.2,-5.8},{20.1,-5.4},{28.2,1.3},{17.9,13.9},{-4,-4.3},{-11,4.2},{6.7,18.7},{7.4,17.9},{10.6,20.6},{6.8,25.3},{-0.2,19.5},{-5,15.7},{-27.7,-3}}}},
  {"way/74625848", {{{-29.9,0},{-22.1,-3.1},{-18.1,-4.8},{-13.4,6.1},{13.6,-5.2},{9.2,-15.9},{19,-19.9},{20,-17.5},{21.6,-13.7},{23.5,-9.2},{24.7,-9.7},{29,1.4},{17,6.5},{13.7,7.9},{1.1,13.3},{-9.1,17.7},{-20.3,22.5},{-24.6,11.6},{-25.1,11.8}}}},
  {"relation/1148845", {{{-50.3,-23},{-33.6,-30.1},{-33.4,-29.6},{-18.1,-36},{-18.1,-36.5},{-11.2,-39.4},{-10.8,-39},{4.8,-45.5},{4.6,-45.8},{21.6,-52.9},{28.4,-36.5},{28,-36.2},{35.4,-17.9},{35.9,-18},{38.7,-11},{38.2,-10.7},{45.5,7.5},{45.9,7.3},{52.9,24.7},{36.5,31.6},{36.2,31.1},{20.6,37.5},{20.7,38},{13.5,41},{13.3,40.5},{-1.6,46.6},{-1.5,47.2},{-18.4,54.2},{-25.4,37.4},{-24.9,37.2},{-32.6,18.8},{-32.9,18.9},{-36,12},{-35.5,11.8},{-42.9,-6.2},{-43.2,-6}},{{-27,-13.1},{-9,30.2},{29.1,14.5},{11,-28.9}}}},
  {"way/74627190", {{{-22.3,-2.7},{-22,-6.6},{-21.6,-8.9},{-20.4,-11.7},{-17.9,-15.5},{-16.3,-17.2},{-14.4,-18.8},{-11.2,-20.7},{-9.9,-21.2},{-6.9,-22},{-5.1,-22.3},{-1.5,-22.5},{3.4,-21.6},{6.7,-19.8},{8.4,-18.8},{11.3,-16.1},{12.5,-14.5},{14.5,-11.3},{15.1,-9.9},{15.5,-8},{18.1,-5.8},{20.4,-8.5},{23.9,-5.5},{31.5,0.9},{27.6,6},{24.9,3.7},{22.9,6.2},{19.6,10.3},{16.2,14.4},{13.3,17.9},{10.5,21.4},{9.5,22.6},{12,24.8},{8,29.6},{0.6,23.4},{-3,20.4},{-0.5,17.3},{-2.2,15.7},{-4.7,15.8},{-7.8,15.3},{-11,14.2},{-12.2,13.6},{-15,11.8},{-16.2,10.7},{-18.3,8.5},{-20,6.1},{-21.8,1.9},{-22,0.3}}}},
  {"relation/1148863", {{{-99.2,11.6},{-89.6,-0.1},{-88.3,-1.7},{-86.1,0.2},{-62.4,-28.9},{-63.6,-29.9},{-64.6,-30.7},{-55,-42.5},{-53.9,-43.8},{-51.8,-42.1},{-45.5,-49.8},{-30.6,-37.5},{-27.7,-41},{-0.5,-74.3},{4.2,-80},{-10.6,-92.4},{-3.9,-100.9},{10.8,-88.5},{13.8,-92.1},{26.6,-81.2},{51.8,-60.3},{57,-57},{61.9,-55.6},{71.2,-42.9},{70.7,-39.4},{70.9,-36.6},{71.2,-35.2},{86.6,3.3},{88.2,7.3},{90.7,13.4},{85.5,15.5},{92.1,32.3},{92.4,32.9},{82.4,37},{82.1,36.3},{75.5,19.6},{25.4,39.8},{32.1,56.5},{32.5,57.6},{23.5,61.3},{24.6,63.8},{8.7,70.2},{7.6,67.4},{-27.3,81.4},{-26.3,84},{-41.7,90.2},{-47.8,74.8},{-48.3,73.5},{-32.8,67.2},{-32,69.2},{2.9,55.2},{2.1,53.3},{16.4,47.5},{15,44},{13.4,40},{11.1,34.3},{14.6,30.9},{17.4,27.3},{19.7,21.8},{21.6,17.2},{22,14.3},{22.2,11.1},{21.7,6},{20.9,2.5},{19.7,-0.2},{17.7,-3.2},{16.6,-2.4},{6.4,-16.9},{7.5,-17.7},{3.3,-21.2},{-1.5,-24.2},{-5.8,-25.9},{-12.4,-27.2},{-17.9,-26.8},{-23.7,-25.2},{-29.8,-22.2},{-33.8,-25.6},{-37.6,-28.9},{-41.1,-31.7},{-51,-19.5},{-52.6,-20.8},{-76.2,8},{-74.4,9.5},{-85.4,22.9}},{{-18.9,-35.3},{-14.5,-35.9},{-8.9,-35.4},{-4.6,-34.7},{-13.4,-42}},{{-7.6,-49},{20.4,-25.6},{38.2,-38.7},{38.6,-41.1},{9.6,-65.9},{8,-65.9},{6.2,-65.8}},{{27.3,27.4},{35.6,24},{31.4,13.3},{30.5,19.9},{29.2,23.6}},{{30.8,-12.5},{44.1,20.6},{64,12.5},{65.5,10.3},{51.4,-25.1},{49,-26}}}},
  {"way/74630181", {{{-33.9,-20.5},{-22.3,-25.3},{-15,-7.2},{-13.6,-7.7},{-10.2,1},{-11.4,1.6},{-8.2,9.6},{-2.2,7.3},{-2.4,6.7},{-0.3,5.9},{-1.8,5.5},{-2.8,4.9},{-4.3,2.9},{-4.8,0.8},{-4.6,-0.3},{-3.7,-2.6},{-2.4,-3.8},{-1.2,-4.4},{-0.2,-4.5},{0.8,-4.4},{2.6,-4},{3.6,-3.2},{4.1,-2.6},{5,-0.9},{5.3,0.3},{5.3,1.4},{5,2.5},{4.1,4},{6.3,3.1},{6.6,3.5},{12.5,1},{9.5,-7},{8.5,-6.7},{4.9,-15.3},{5.9,-15.8},{-1.2,-33.6},{10.6,-38.4},{17.8,-20.7},{18.9,-21.1},{22.6,-12.4},{21.4,-12},{23.9,-5.7},{25.6,-6.3},{27.5,-1.4},{27,-1},{32.4,12.4},{23,16.2},{21.3,12.2},{11.3,16.2},{7.2,18},{6.3,18.4},{-5.8,23.6},{-4.2,27.6},{-13.8,31.5},{-19.2,18.1},{-19.9,18.4},{-22.1,13.3},{-20.4,12.6},{-22.8,6.5},{-23.9,7},{-27.6,-2},{-26.5,-2.6}}}},
  {"relation/1149004", {{{-44.1,-38.3},{-33.6,-42.7},{-31,-43.8},{-24.7,-46.4},{-22.6,-47.4},{-16.6,-49.9},{-0.4,-56.7},{8.8,-60.5},{14.7,-46},{10.7,-44.2},{28.3,-2.1},{23.6,-0.2},{24.5,2.2},{29.3,0.1},{33.7,10.8},{29.9,15.5},{31.2,18.3},{23.9,27.1},{23.6,26.5},{23.3,25.9},{-4,37.3},{-1,44.9},{0,47.1},{-5.3,49.1},{-12.1,32.4},{12.6,22.3},{12.6,21.9},{15.5,20.6},{15.9,20.2},{16.6,19.2},{16.7,17.7},{13.7,10.5},{14.2,10.3},{-1,-26.6},{-29.6,-14.4},{-22.8,2.6},{-15.3,20.8},{-16.7,21.4},{-17.5,21.8},{-19.3,22.6},{-26.7,4.3},{-34.9,-15.7}},{{-35,-37.7},{-30.6,-26.9},{-4.6,-37.7},{-8.7,-48.5}}}},
  {"way/74633639", {{{-42,-14.8},{10.5,-35.5},{14,-27.3},{13.6,-27.1},{25,1.1},{25.6,1.1},{28.8,9.3},{18.7,13.8},{19,14.6},{13.5,17},{-14.7,29},{-22.6,32.4},{-26.1,24},{14.1,6.2},{2.8,-22.7},{-38.4,-6.3}}}},
  {"relation/1172410", {{{-96.6,-33.5},{-81.5,-39.7},{-80.4,-36.8},{-45.4,-51},{-46.5,-53.7},{-30.9,-60.1},{-29.8,-57.5},{-20.6,-61.2},{-20.1,-59.9},{-14,-43.5},{37.2,-64},{30.6,-80.4},{30,-81.8},{40.3,-85.8},{40.5,-85.3},{58.6,-40.5},{65.9,-22.6},{64.8,-22.3},{65.2,-20.8},{63.8,-19.9},{62.5,-19},{61.4,-17.7},{61.1,-16.6},{61.1,-14.9},{63.2,-1.8},{63.5,0.4},{64.8,2},{65.9,3},{67.6,3.7},{68.7,3.9},{69.5,3.8},{69.3,5.6},{70.5,5.7},{63,74.3},{52.5,72.9},{52.7,71.2},{54.5,53.3},{-0.1,47.8},{-0.4,52},{-1.7,65.5},{-1.8,66.6},{-11.6,65.7},{-11.9,68.6},{-28.8,66.8},{-28.5,63.7},{-65.9,59.7},{-66.2,62.8},{-82.8,61},{-80.9,43.4},{-64.3,45.2},{-64.5,47.2},{-27.1,51.3},{-26.9,49.3},{-11.3,50.9},{-11,46.8},{-10.7,43.4},{-10.2,38},{-9.9,35.3},{-5.8,33.8},{-1.1,30.9},{1.7,28.4},{2.6,27.4},{3.7,26.2},{5.4,23.3},{6.9,20.9},{7.8,18.8},{8.7,16.2},{9.2,13.9},{9.5,11.3},{9.3,7.7},{8.6,7.8},{6.9,-8.1},{7.7,-8.2},{6.7,-11},{4.9,-14.8},{3.4,-17},{1.4,-19.3},{-0.4,-21.2},{-2.2,-22.9},{-4.9,-24.4},{-7.1,-25.7},{-10.6,-26.8},{-13.4,-27.6},{-16.1,-28},{-19.6,-28},{-21.1,-32},{-22.1,-34.6},{-24,-39.7},{-25.1,-42.9},{-39.7,-36.9},{-40.7,-39.3},{-75.6,-25},{-74.8,-23},{-89.9,-16.9}},{{-2.3,-36.1},{-1.1,-32.7},{1.7,-31.5},{7.7,-34},{5.6,-39.3}},{{8.1,37.4},{12.7,37.9},{16.8,38.3},{17.4,32.4},{11.3,31.9},{8.4,34.6}},{{14.1,-42.8},{26.1,-11.7},{56.5,-16},{41.3,-53.8}},{{26,39.3},{55.5,42.4},{59.7,2.6},{29.4,6.6}}}},
  {"relation/1148826", {{{-75.4,-10.6},{-53.3,-19.3},{-54.1,-21.3},{-56.2,-26.5},{-61.8,-40.6},{-58.5,-41.9},{-54.2,-31},{-25.1,42.5},{21.1,24.3},{-8.4,-49.4},{-22.2,-43.7},{-26.4,-54.7},{-4.5,-63.3},{-4.3,-62.7},{2,-65.2},{6,-54.9},{-0.6,-52.2},{2.8,-44.1},{6.9,-45.6},{17.4,-19.1},{13.2,-17.3},{28.5,21.2},{40,16.4},{11.5,-52.2},{19.4,-55.4},{19.6,-54.9},{21.6,-50.3},{23.3,-45.9},{27.8,-35},{34.1,-19.7},{46.7,11.1},{49,17},{51.5,22.9},{53.2,27},{57.9,38.6},{57.6,38.7},{41,45.3},{27.5,50.7},{13,56.4},{10.5,49.9},{47.7,35.4},{43.5,25.1},{27.9,31.2},{29.1,34.6},{16.2,39.7},{14.9,36.6},{-38.5,57.7},{-32,74.3},{-34,75.1},{-39.7,77.4},{-40,77.5},{-48.6,56.2},{-69.1,5.1}},{{-66.1,-6.7},{-43.3,49.6},{-31.6,45},{-42.9,16.9},{-44.9,17.8},{-45.7,15.9},{-46.9,16.4},{-57.5,-10.2}}}},
  };
  return M;
}

// communs.ts:16 colours
inline const Rgb CHURCH_STONE = hex("#e3d8c0");
// communs.ts:18 Saint-Louis's crossing dome
constexpr double CROSSING_DRUM = 3, CROSSING_R = 0.55;
// communs.ts:30 TOWERS
struct TowersT { double at, back, w, stage0, stage1, domeR, domeH, lantern0, lantern1, ball, spire; };
constexpr TowersT TOWERS{0.74, 5, 9.5, 15.1, 27, 3.9, 3.6, 0.9, 2.6, 0.6, 4};
// communs.ts:31 FRONT
struct FrontT { double lower0, lower1, entab, upper0, upper1, pedH, centre, proud, r, pair0, pair1, pair2, light, shadow; };
constexpr FrontT FRONT{1.5, 13.5, 1.6, 15.1, 25.5, 5, 0.3, 1.2, 0.8, 0.32, 0.13, 0.6, 1.14, 0.78};

// communs.ts:39 Dep
struct Dep {
  std::string stone;
  std::optional<std::string> trim, slate;
  double eaves, rise, inset, bay, win;
  std::vector<palaces::Storey> storeys;
  bool dormers;
};

// communs.ts:42-61 (Storey fields: y, h, arched, sill)
inline const Dep MINISTRES{"#e6dac0", std::nullopt, std::nullopt, 11, 3.6, 1.6, 3.8, 1.5, {{0, 3.2, true, 0.5}, {5.4, 3.4, false, 0.4}}, true};
inline const Dep COMMUN{"#a5543d", std::string("#e6dac0"), std::nullopt, 14, 4, 1.8, 3.6, 1.4, {{0, 3.0, true, 0.6}, {4.8, 2.8, false, 0.4}, {9.2, 2.6, false, 0.4}}, true};
inline const Dep RESERVOIRS{"#e4d8be", std::nullopt, std::nullopt, 13, 3.6, 1.6, 3.6, 1.4, {{0, 3.0, false, 0.6}, {4.6, 2.8, false, 0.4}, {8.6, 2.6, false, 0.4}}, true};
inline const Dep ECURIE{"#e3d6ba", std::nullopt, std::nullopt, 12, 4, 1.8, 4, 1.6, {{0, 4.0, true, 0.6}, {6.2, 3.2, false, 0.4}}, true};
// communs.ts:67 a town hôtel of the court: stone, `n` storeys, mansard
inline Dep hotel(int n, const std::string& stone = "#e5d9bf") {
  Dep d{stone, std::nullopt, std::nullopt, 1 + n * 3.9, 3.6, 1.6, 3.6, 1.4, {}, true};
  for (int i = 0; i < n; i++) d.storeys.push_back({i * 3.9, i == 0 ? 2.9 : 2.6, false, 0.5});
  return d;
}
// communs.ts:70 the Hôtel de ville: { ...COMMUN, eaves: 13, rise: 5 }
inline Dep mairie() { Dep d = COMMUN; d.eaves = 13; d.rise = 5; return d; }
inline const Dep PAUME{"#e2d5b9", std::nullopt, std::nullopt, 11, 3.5, 1.2, 4.5, 2.0, {{6, 3.2, false, 0.3}}, false};

// communs.ts:78 BY_REF
inline Dep byRef(const std::string& ref) {
  if (ref == "relation/1172410" || ref == "relation/1148863") return ECURIE;
  if (ref == "relation/1148826") return hotel(3);
  if (ref == "relation/1149004") return hotel(3, "#e8dec8");
  if (ref == "relation/1148845") return COMMUN;
  if (ref == "way/74622120") return hotel(2);
  if (ref == "way/74625848" || ref == "way/74627190") return hotel(3);
  if (ref == "way/74633639") return hotel(4, "#e8dec8");
  if (ref == "way/55697735") return PAUME;
  return mairie();   // way/74630181
}

// communs.ts:92,103 the dressing: palette(d.stone, d.slate ?? '#3f474d'), trim over it, extruded
inline void extrudeDep(MeshBuilder& out, const std::vector<Ring>& rings, const Dep& d) {
  palaces::Pal p = palaces::palette(d.stone, d.slate ? *d.slate : "#3f474d");
  if (d.trim) { p.trim = hex(*d.trim); p.deep = shade(hex(*d.trim), 0.86); }
  palaces::ExtrudeOpts o;
  o.eaves = d.eaves; o.storeys = d.storeys; o.bay = d.bay; o.win = d.win; o.rise = d.rise; o.inset = d.inset; o.dormers = d.dormers;
  palaces::extrude(out, rings, p, o);
}

// communs.ts:87 a dependency drawn on its OSM plan with its courts, registered onto the fit
inline void planned(MeshBuilder& out, const Fit& fit, const std::string& ref) {
  const auto& rings = PLANS().at(ref);
  const Dep d = byRef(ref);
  std::vector<enframe::EN> r0;
  for (const auto& p : rings[0]) r0.push_back({p[0], p[1]});
  const enframe::Frame F = enframe::registerRing(r0, fit);
  std::vector<Ring> local;
  for (const auto& r : rings) { Ring q; for (const auto& p : r) q.push_back(F.xz(p[0], p[1])); local.push_back(q); }
  extrudeDep(out, local, d);
}

// communs.ts:102
inline void dep(MeshBuilder& out, const Fit& fit, const Dep& d) {
  const Ring ring = fit.ring && fit.ring->size() >= 3 ? *fit.ring
      : Ring{P2{-fit.hx, -fit.hz}, P2{fit.hx, -fit.hz}, P2{fit.hx, fit.hz}, P2{-fit.hx, fit.hz}};
  extrudeDep(out, std::vector<Ring>{ring}, d);
}

// communs.ts:174 the columns, entablatures and pediment of Saint-Louis's front; the towers
inline void saintLouisTowers(MeshBuilder& out, const Fit& fit, const Rgb& c, const Rgb& dark) {
  const TowersT& T = TOWERS;
  const double h = T.w / 2;
  const Rgb lead = hex("#4a5257"), glass = hex("#24282b");
  for (const double s : {-1.0, 1.0}) {
    const double x = s * fit.hx * T.at, z = -fit.hz + T.back;
    box(out, x, T.stage1 / 2, z, h, T.stage1 / 2, h, CHURCH_STONE);
    box(out, x, T.stage1 + 0.35, z, h + 0.5, 0.35, h + 0.5, c);
    box(out, x, T.stage0, z, h + 0.35, 0.3, h + 0.35, c);
    for (const auto& ab : {std::array<double, 2>{-1, -1}, {1, -1}, {-1, 1}, {1, 1}}) box(out, x + ab[0] * (h - 0.3), (T.stage0 + T.stage1) / 2, z + ab[1] * (h - 0.3), 0.5, (T.stage1 - T.stage0) / 2, 0.5, c);
    const double oy = T.stage0 + 2, oh = (T.stage1 - T.stage0) * 0.62;
    palaces::rectOn(out, Face::mz, z - h, x - 1.1, x + 1.1, oy, oy + oh, glass, 0.04);
    palaces::rectOn(out, Face::pz, z + h, x - 1.1, x + 1.1, oy, oy + oh, glass, 0.04);
    palaces::rectOn(out, Face::mx, x - h, z - 1.1, z + 1.1, oy, oy + oh, glass, 0.04);
    palaces::rectOn(out, Face::px, x + h, z - 1.1, z + 1.1, oy, oy + oh, glass, 0.04);
    const double y = T.stage1 + 0.7;
    prism(out, x, z, y, y + 0.9, T.domeR, 8, dark);
    dome(out, x, z, y + 0.9, T.domeR, T.domeH, lead, 8, &c);
    const double ly = y + 0.9 + T.domeH * 0.9;
    prism(out, x, z, ly, ly + T.lantern1, T.lantern0, 8, c);
    dome(out, x, z, ly + T.lantern1, T.lantern0 * 1.1, T.lantern0, lead, 8);
    const double by = ly + T.lantern1 + T.lantern0;
    prism(out, x, z, by, by + T.ball * 2, T.ball, 8, lead, FIXED, T.ball * 0.3);
    prism(out, x, z, by + T.ball * 2, by + T.ball * 2 + T.spire, 0.06, 4, lead);
  }
}

// communs.ts:153
inline void saintLouisFront(MeshBuilder& out, const Fit& fit) {
  const FrontT& F = FRONT;
  const double z = -fit.hz - F.proud, hx = fit.hx;
  const Rgb c = shade(CHURCH_STONE, F.light);
  const double cw = hx * F.centre;
  const Rgb back = shade(CHURCH_STONE, F.shadow);
  palaces::rectOn(out, Face::mz, -fit.hz, -hx * 0.68, hx * 0.68, F.lower0, F.lower1, back, 0.08);
  palaces::rectOn(out, Face::mz, -fit.hz, -cw, cw, F.upper0, F.upper1, back, 0.08);
  for (int k = 0; k < 4; k++) palaces::rectOn(out, Face::mz, -fit.hz - F.proud - 0.6 - k * 0.45, -hx * 0.75, hx * 0.75, 0, 0.3 * (4 - k), c, 0.45);
  for (const double t : {F.pair0, F.pair1, F.pair2}) for (const double s : {-1.0, 1.0}) palaces::pairOn(out, Face::mz, z, s * hx * t, F.lower0, F.lower1, F.r, c, 1.3);
  palaces::rectOn(out, Face::mz, z, -hx * 0.68, hx * 0.68, F.lower1, F.lower1 + F.entab, c, F.proud + 0.25);
  for (const double s : {-1.0, 1.0}) palaces::pairOn(out, Face::mz, z, s * cw * 0.8, F.upper0, F.upper1, F.r * 0.9, c, 1.2);
  palaces::rectOn(out, Face::mz, z, -cw - 0.6, cw + 0.6, F.upper1, F.upper1 + F.entab, c, F.proud + 0.25);
  palaces::pedimentOn(out, Face::mz, z, -cw - 0.6, cw + 0.6, F.upper1 + F.entab, F.pedH, 0.8, c);
  saintLouisTowers(out, fit, c, back);
}

}  // namespace communs_ts

// communs.ts:97 the builder for a planned dependency: the entry's first OSM ref picks the plan
inline void versaillesGrandeEcurie(MeshBuilder& out, const Fit& fit) { communs_ts::planned(out, fit, "relation/1172410"); }
inline void versaillesPetiteEcurie(MeshBuilder& out, const Fit& fit) { communs_ts::planned(out, fit, "relation/1148863"); }
inline void versaillesEcuriesReine(MeshBuilder& out, const Fit& fit) { communs_ts::planned(out, fit, "relation/1148826"); }
inline void versaillesRecollets(MeshBuilder& out, const Fit& fit) { communs_ts::planned(out, fit, "relation/1149004"); }
inline void versaillesGrandCommunPlan(MeshBuilder& out, const Fit& fit) { communs_ts::planned(out, fit, "relation/1148845"); }
inline void versaillesChancellerie(MeshBuilder& out, const Fit& fit) { communs_ts::planned(out, fit, "way/74622120"); }
inline void versaillesGuerreMarine(MeshBuilder& out, const Fit& fit) { communs_ts::planned(out, fit, "way/74625848"); }
inline void versaillesAffairesEtrangeres(MeshBuilder& out, const Fit& fit) { communs_ts::planned(out, fit, "way/74627190"); }
inline void versaillesChefferieGenie(MeshBuilder& out, const Fit& fit) { communs_ts::planned(out, fit, "way/74633639"); }
inline void versaillesJeuDePaume(MeshBuilder& out, const Fit& fit) { communs_ts::planned(out, fit, "way/55697735"); }
inline void versaillesHotelDeVille(MeshBuilder& out, const Fit& fit) { communs_ts::planned(out, fit, "way/74630181"); }

// communs.ts:113-115
inline void versaillesMinistres(MeshBuilder& out, const Fit& fit) { communs_ts::dep(out, fit, communs_ts::MINISTRES); }
inline void versaillesGrandCommun(MeshBuilder& out, const Fit& fit) { communs_ts::dep(out, fit, communs_ts::COMMUN); }
inline void versaillesReservoirs(MeshBuilder& out, const Fit& fit) { communs_ts::dep(out, fit, communs_ts::RESERVOIRS); }

// communs.ts:150 the Théâtre Montansier
inline void versaillesMontansier(MeshBuilder& out, const Fit& fit) { communs_ts::dep(out, fit, communs_ts::hotel(3, "#e6dbc3")); }

// communs.ts:158 the Cathédrale Saint-Louis
inline void versaillesSaintLouis(MeshBuilder& out, const Fit& fit) {
  using namespace communs_ts;
  ChurchSpec spec;
  spec.nave = Nave{7, 2, "gable", "low"};
  spec.aisles = Aisles{"lean-to"};
  spec.transept = Transept{"projecting"};
  spec.chancel = Chancel{"apse"};
  spec.tower = std::nullopt;
  spec.front = Front{"pediment", "triple", "none", 4};
  spec.walls = Walls{"limestone", "round", "none", CHURCH_STONE, false};
  spec.crossingDome = CrossingDome{CROSSING_DRUM, CROSSING_R, std::nullopt};
  church(out, fit, spec);
  saintLouisFront(out, fit);
}

// communs.ts:176 Notre-Dame de Versailles
inline void versaillesNotreDame(MeshBuilder& out, const Fit& fit) {
  using namespace communs_ts;
  ChurchSpec spec;
  spec.nave = Nave{6, 2, "gable", "low"};
  spec.aisles = Aisles{"lean-to"};
  spec.transept = Transept{"flush"};
  spec.chancel = Chancel{"apse"};
  spec.tower = ChurchTowerSpec{"twin", 2, "square", "dome"};
  spec.front = Front{"pediment", "triple", "oculus", 3};
  spec.walls = Walls{"limestone", "round", "none", CHURCH_STONE, false};
  church(out, fit, spec);
}

}  // namespace geo
