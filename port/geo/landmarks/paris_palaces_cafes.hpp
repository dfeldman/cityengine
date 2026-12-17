// landmarks/paris/palaces/cafes.ts — nine Paris cafes: Flore, Deux Magots, Fouquet's, La Coupole, Le Dome, La Rotonde, Maxim's,
// Bouillon Chartier, Laduree. Line-by-line; `// cafes.ts:N`. A style object `{ ...style, k: v }` is a CafeStyle copy with fields set.
#pragma once
#include <array>
#include <cmath>
#include <string>
#include <vector>
#include "kit.hpp"
#include "fit.hpp"
#include "paris_palaces_common.hpp"
#include "paris_kit_cafe.hpp"

namespace geo {
namespace cafes_ts {

using cafe_ts::CAFE_DEFAULT;
using cafe_ts::CafeStyle;

// cafes.ts:8 Tunable: the generic Haussmann block above a cafe, per cafe
struct Above { double hx, hz, eaves; std::string wall, slate; double bay; std::vector<double> floors; };

// cafes.ts:10
inline void above(MeshBuilder& out, const Above& a, double ground) {
  const Rgb wall = hex(a.wall);
  const Rgb glass = hex("#2b3036");
  const Rgb frame = hex("#b9b09a");
  block(out, -a.hx, a.hx, -a.hz, a.hz, 0, a.eaves, wall);
  block(out, -a.hx - 0.1, a.hx + 0.1, -a.hz - 0.1, a.hz + 0.1, ground, ground + 0.35, hex("#cfc6b0"));
  for (const double y : a.floors) {
    windows(out, Face::mz, -a.hz, -a.hx + 0.8, a.hx - 0.8, y, 1.0, 2.0, a.bay, glass, &frame);
    windows(out, Face::px, a.hx, -a.hz + 0.8, a.hz - 0.8, y, 1.0, 2.0, a.bay, glass, &frame);
    windows(out, Face::mx, -a.hx, -a.hz + 0.8, a.hz - 0.8, y, 1.0, 2.0, a.bay, glass, &frame);
    windows(out, Face::pz, a.hz, -a.hx + 0.8, a.hx - 0.8, y, 1.0, 2.0, a.bay, glass, &frame);
  }
  block(out, -a.hx - 0.15, a.hx + 0.15, -a.hz - 0.15, a.hz + 0.15, a.eaves - 0.3, a.eaves, hex("#cfc6b0"));
  roof(out, -a.hx, a.hx, -a.hz, a.hz, a.eaves, 4.2, 2.2, 2.2, hex(a.slate));
}

// cafes.ts:28 Café de Flore: OSM way 124592808's box turned to the Boulevard Saint-Germain
constexpr double FLORE_HX = 7.75, FLORE_HZ = 4.9;
inline Above FLORE_UP() { return {FLORE_HX, FLORE_HZ, 19, "#d9cfb6", "#4f565b", 2.7, {5.2, 8.3, 11.4, 14.5}}; }

// cafes.ts:32 Les Deux Magots: OSM way 124592746's box
constexpr double MAGOTS_HX = 12.45, MAGOTS_HZ = 17.75;
inline Above MAGOTS_UP() { return {MAGOTS_HX, MAGOTS_HZ, 21, "#d6cbb0", "#4a5156", 2.8, {5.0, 8.1, 11.2, 14.3, 17.4}}; }

// cafes.ts:52 Fouquet's: OSM ways 138208766 + 138208828
constexpr double FOUQUET_HX = 18.8, FOUQUET_HZ = 17;
inline Above FOUQUET_UP() { return {FOUQUET_HX, FOUQUET_HZ, 20, "#ddd3bb", "#4a5156", 3, {5.4, 8.6, 11.8, 15}}; }

// cafes.ts:72 La Coupole: OSM way 79621186
constexpr double COUPOLE_HX = 24, COUPOLE_HZ = 14;
inline Above COUPOLE_UP() { return {COUPOLE_HX, COUPOLE_HZ, 22, "#cfc4a8", "#4a5156", 2.8, {6.2, 9.3, 12.4, 15.5, 18.6}}; }

// cafes.ts:90 Le Dome: OSM way 79621503
constexpr double DOME_HX = 15, DOME_HZ = 12;
inline Above DOME_UP() { return {DOME_HX, DOME_HZ, 24, "#d4c8aa", "#4f565b", 2.8, {5.6, 8.7, 11.8, 14.9, 18, 21}}; }

// cafes.ts:108 La Rotonde: OSM way 64113838
constexpr double ROTONDE_HX = 15, ROTONDE_HZ = 12;
inline Above ROTONDE_UP() { return {ROTONDE_HX, ROTONDE_HZ, 22, "#d8cdb0", "#4f565b", 2.8, {5.6, 8.7, 11.8, 14.9, 18}}; }

// cafes.ts:126 Maxim's: OSM way 67109756
constexpr double MAXIMS_HX = 8, MAXIMS_HZ = 6;
inline Above MAXIMS_UP() { return {MAXIMS_HX, MAXIMS_HZ, 21, "#d8cdb2", "#4a5156", 2.8, {5.4, 8.5, 11.6, 14.7, 17.8}}; }

// cafes.ts:142 Bouillon Chartier: OSM way 1085278; Tunable: the passage entry's width, the lamps' height and spacing
constexpr double CHARTIER_HX = 5.5, CHARTIER_HZ = 6;
inline Above CHARTIER_UP() { return {CHARTIER_HX, CHARTIER_HZ, 17, "#cfc4a6", "#4a5156", 2.7, {5.6, 8.6, 11.6, 14.4}}; }
constexpr double CHARTIER_DOOR = 2.6;
constexpr double CHARTIER_LAMP_Y = 4.2, CHARTIER_LAMP_STEP = 3.6, CHARTIER_LAMP_SIZE = 0.45;

// cafes.ts:168 Laduree: OSM way 926307484
constexpr double LADUREE_HX = 5.6, LADUREE_HZ = 6;
inline Above LADUREE_UP() { return {LADUREE_HX, LADUREE_HZ, 18, "#dcd2b8", "#4a5156", 2.8, {5.4, 8.4, 11.4, 14.4}}; }

}  // namespace cafes_ts

// cafes.ts:36 Café de Flore, 172 boulevard Saint-Germain.
inline void cafeDeFlore(MeshBuilder& out, const Fit& fit) {
  using namespace cafes_ts;
  palaces::fitted(out, fit, FLORE_HX, FLORE_HZ, [](MeshBuilder& q) {
    above(q, FLORE_UP(), 4.4);
    CafeStyle style = CAFE_DEFAULT();
    style.wood = hex("#2c4a3a"); style.fascia = hex("#2c4a3a"); style.fasciaText = "CAFE DE FLORE"; style.height = 4.4;
    style.awning = {hex("#6e1f24"), hex("#e9e1cc")};
    style.awningText = ""; style.chairs = hex("#b87a3d"); style.rows = 1; style.terraceDepth = 3.2;
    cafeFront(q, Face::mz, -FLORE_HZ, -FLORE_HX + 0.2, FLORE_HX - 0.2, style);
    CafeStyle s2 = style; s2.fasciaText = "";
    cafeFront(q, Face::px, FLORE_HX, -FLORE_HZ + 0.3, 1.5, s2);
  });
}

// cafes.ts:41 Les Deux Magots, 6 place Saint-Germain-des-Prés.
inline void lesDeuxMagots(MeshBuilder& out, const Fit& fit) {
  using namespace cafes_ts;
  palaces::fitted(out, fit, MAGOTS_HX, MAGOTS_HZ, [](MeshBuilder& q) {
    above(q, MAGOTS_UP(), 4.6);
    CafeStyle style = CAFE_DEFAULT();
    style.wood = hex("#264a34"); style.fascia = hex("#264a34"); style.fasciaText = "LES DEUX MAGOTS"; style.height = 4.6; style.fasciaLetter = 0.55;
    style.awning = {hex("#2f5a3f")}; style.awningText = "LES DEUX MAGOTS"; style.awningLetter = hex("#efe8d2");
    style.chairs = hex("#a8692f"); style.rows = 2; style.terraceDepth = 4.4;
    cafeFront(q, Face::mz, -MAGOTS_HZ, -MAGOTS_HX + 0.2, MAGOTS_HX - 0.2, style);
    CafeStyle s2 = style; s2.fasciaText = ""; s2.awningText = ""; s2.rows = 1; s2.terraceDepth = 3;
    cafeFront(q, Face::px, MAGOTS_HX, -MAGOTS_HZ + 0.3, -MAGOTS_HZ + 10, s2);
  });
}

// cafes.ts:56 Fouquet's, 99 avenue des Champs-Élysées.
inline void fouquets(MeshBuilder& out, const Fit& fit) {
  using namespace cafes_ts;
  palaces::fitted(out, fit, FOUQUET_HX, FOUQUET_HZ, [](MeshBuilder& q) {
    above(q, FOUQUET_UP(), 4.8);
    const Rgb red = hex("#a3141c");
    CafeStyle style = CAFE_DEFAULT();
    style.wood = hex("#5a1218"); style.fascia = hex("#5a1218"); style.fasciaText = "FOUQUET'S"; style.height = 4.8; style.fasciaLetter = 0.6;
    style.awning = {red}; style.awningText = "FOUQUET'S"; style.awningLetter = hex("#f1e7cf"); style.awningDepth = 2.4; style.awningDrop = 0.8;
    style.awningBay = 4; style.valance = 0.45; style.chairs = red; style.rows = 2; style.terraceDepth = 5;
    cafeFront(q, Face::mz, -FOUQUET_HZ, -FOUQUET_HX + 0.2, FOUQUET_HX - 0.2, style);
    CafeStyle s2 = style; s2.awningText = "";
    cafeFront(q, Face::mx, -FOUQUET_HX, -FOUQUET_HZ + 0.3, FOUQUET_HZ - 0.3, s2);
  });
}

// cafes.ts:76 La Coupole: the long low Art Deco front.
inline void laCoupole(MeshBuilder& out, const Fit& fit) {
  using namespace cafes_ts;
  palaces::fitted(out, fit, COUPOLE_HX, COUPOLE_HZ, [](MeshBuilder& q) {
    above(q, COUPOLE_UP(), 5.2);
    const Rgb red = hex("#a3141c");
    CafeStyle s = CAFE_DEFAULT();
    s.wood = hex("#3a2418"); s.fascia = hex("#3a2418"); s.fasciaText = ""; s.height = 4.2; s.glass = hex("#2a2b2a"); s.mullion = 2.4;
    s.signText = "LA COUPOLE"; s.signLetter = 1.1; s.signBoard = hex("#16231d"); s.signHeight = 1.7; s.signRise = 0.15;
    s.pierStep = 4.8; s.pierWidth = 0.45; s.awning = {red}; s.awningText = "LA COUPOLE"; s.awningDepth = 2.3; s.awningDrop = 0.9;
    s.awningBay = 4.8; s.valance = 0.45; s.chairs = hex("#7a1d1d"); s.rows = 2; s.terraceDepth = 4.4;
    cafeFront(q, Face::mz, -COUPOLE_HZ, -COUPOLE_HX + 0.2, COUPOLE_HX - 0.2, s);
  });
}

// cafes.ts:94 Le Dome: a cream Art Deco front, dark-green awnings round the Raspail corner.
inline void leDome(MeshBuilder& out, const Fit& fit) {
  using namespace cafes_ts;
  palaces::fitted(out, fit, DOME_HX, DOME_HZ, [](MeshBuilder& q) {
    above(q, DOME_UP(), 4.6);
    const Rgb green = hex("#1f4a3a");
    CafeStyle style = CAFE_DEFAULT();
    style.wood = hex("#d9cfae"); style.fascia = hex("#1f4a3a"); style.fasciaText = "LE DOME"; style.height = 4.4; style.fasciaLetter = 0.6; style.signText = "";
    style.pierStep = 3.6; style.pierWidth = 0.35; style.awning = {green}; style.awningText = "LE DOME"; style.awningDepth = 2.2; style.awningDrop = 0.8;
    style.awningBay = 3.6; style.chairs = hex("#9a5f2c"); style.rows = 2; style.terraceDepth = 4;
    cafeFront(q, Face::mz, -DOME_HZ, -DOME_HX + 0.2, DOME_HX - 0.2, style);
    CafeStyle s2 = style; s2.fasciaText = ""; s2.awningText = ""; s2.rows = 1; s2.terraceDepth = 3;
    cafeFront(q, Face::px, DOME_HX, -DOME_HZ + 0.3, DOME_HZ - 0.3, s2);
  });
}

// cafes.ts:112 La Rotonde: red awnings and red wicker on the corner terrace.
inline void laRotonde(MeshBuilder& out, const Fit& fit) {
  using namespace cafes_ts;
  palaces::fitted(out, fit, ROTONDE_HX, ROTONDE_HZ, [](MeshBuilder& q) {
    above(q, ROTONDE_UP(), 4.6);
    const Rgb red = hex("#b3171f");
    CafeStyle style = CAFE_DEFAULT();
    style.wood = hex("#4a1a1c"); style.fascia = hex("#4a1a1c"); style.fasciaText = "LA ROTONDE"; style.height = 4.4; style.fasciaLetter = 0.6; style.signText = "";
    style.pierStep = 3.6; style.pierWidth = 0.3; style.awning = {red}; style.awningText = "LA ROTONDE"; style.awningDepth = 2.3; style.awningDrop = 0.85;
    style.awningBay = 3.7; style.chairs = red; style.rows = 2; style.terraceDepth = 4.2;
    cafeFront(q, Face::mz, -ROTONDE_HZ, -ROTONDE_HX + 0.2, ROTONDE_HX - 0.2, style);
    CafeStyle s2 = style; s2.fasciaText = ""; s2.awningText = ""; s2.rows = 1; s2.terraceDepth = 3;
    cafeFront(q, Face::px, ROTONDE_HX, -ROTONDE_HZ + 0.3, ROTONDE_HZ - 0.3, s2);
  });
}

// cafes.ts:130 Maxim's, 3 rue Royale.
inline void maxims(MeshBuilder& out, const Fit& fit) {
  using namespace cafes_ts;
  palaces::fitted(out, fit, MAXIMS_HX, MAXIMS_HZ, [](MeshBuilder& q) {
    above(q, MAXIMS_UP(), 4.6);
    CafeStyle style = CAFE_DEFAULT();
    style.wood = hex("#4a1512"); style.fascia = hex("#3a0f0e"); style.fasciaText = "MAXIM'S"; style.height = 4.6; style.fasciaLetter = 0.7; style.mullion = 1.2;
    style.awning = {hex("#8f1a20")}; style.awningText = "MAXIM'S"; style.awningLetter = hex("#e7c768"); style.awningDepth = 1.8; style.awningDrop = 0.8;
    style.awningBay = 4; style.chairs = hex("#6b2420"); style.rows = 1; style.terraceDepth = 2.6;
    cafeFront(q, Face::mz, -MAXIMS_HZ, -MAXIMS_HX + 0.2, MAXIMS_HX - 0.2, style);
  });
}

// cafes.ts:149 Bouillon Chartier, 7 rue du Faubourg-Montmartre.
inline void bouillonChartier(MeshBuilder& out, const Fit& fit) {
  using namespace cafes_ts;
  palaces::fitted(out, fit, CHARTIER_HX, CHARTIER_HZ, [](MeshBuilder& q) {
    above(q, CHARTIER_UP(), 4.9);
    CafeStyle style = CAFE_DEFAULT();
    style.wood = hex("#4b2e1c"); style.fascia = hex("#4b2e1c"); style.fasciaText = ""; style.height = 4.9; style.mullion = 1.4;
    style.signText = "BOUILLON CHARTIER"; style.signLetter = 0.55; style.signBoard = hex("#e4d29a"); style.signGold = hex("#3a2012");
    style.signHeight = 1.2; style.signRise = 0.1;
    style.awning = {hex("#6a1f1c")}; style.awningText = ""; style.awningDepth = 1.0; style.awningDrop = 0.5; style.awningBay = 3.6; style.valance = 0.3;
    style.chairs = hex("#3a2012"); style.rows = 0; style.terraceDepth = 1.5;
    cafeFront(q, Face::mz, -CHARTIER_HZ, -CHARTIER_HX + 0.2, CHARTIER_HX - 0.2, style);
    const double z = -CHARTIER_HZ;
    block(q, -CHARTIER_DOOR / 2, CHARTIER_DOOR / 2, z - 0.12, z + 0.1, 0, 3.4, hex("#15100c"));
    for (double x = -CHARTIER_HX + 1.4; x <= CHARTIER_HX - 1.3; x += CHARTIER_LAMP_STEP) {
      const double s = CHARTIER_LAMP_SIZE / 2;
      block(q, x - 0.04, x + 0.04, z - 0.5, z - 0.1, CHARTIER_LAMP_Y + 0.3, CHARTIER_LAMP_Y + 0.38, hex("#1a1a1a"));
      block(q, x - s, x + s, z - 0.5 - s, z - 0.5 + s, CHARTIER_LAMP_Y - 0.3, CHARTIER_LAMP_Y + 0.3, hex("#f3e2a6"));
    }
  });
}

// cafes.ts:172 Ladurée, 75 avenue des Champs-Élysées.
inline void laduree(MeshBuilder& out, const Fit& fit) {
  using namespace cafes_ts;
  palaces::fitted(out, fit, LADUREE_HX, LADUREE_HZ, [](MeshBuilder& q) {
    above(q, LADUREE_UP(), 4.6);
    const Rgb green = hex("#6f9c80");
    CafeStyle s = CAFE_DEFAULT();
    s.wood = hex("#b7d0bd"); s.fascia = hex("#a9c7b2"); s.fasciaText = "LADUREE"; s.height = 4.6; s.fasciaLetter = 0.7; s.mullion = 1.3;
    s.awning = {green}; s.awningText = "LADUREE"; s.awningLetter = hex("#f1e9cf"); s.awningDepth = 1.9; s.awningDrop = 0.75; s.awningBay = 2.8;
    s.chairs = hex("#8fb39b"); s.tableTop = hex("#efe9d6"); s.rows = 1; s.terraceDepth = 2.8;
    cafeFront(q, Face::mz, -LADUREE_HZ, -LADUREE_HX + 0.2, LADUREE_HX - 0.2, s);
  });
}

}  // namespace geo
