// landmarks/paris/temple-front.ts — the classical temple fronts (the Madeleine). Line-by-line; `// temple-front.ts:N`.
// Only `madeleine` is wired up (assembleePortico is the same temple() with another spec; ecoleMilitairePortico is its own file).
#pragma once
#include "gothic.hpp"
#include "../js_trig.hpp"

namespace geo {
namespace temple_front {

struct TempleSpec { bool peripteral; int front; double col, podium; std::optional<double> width; };  // :19

// :31
inline void temple(MeshBuilder& out, const Fit& fit, const TempleSpec& t) {
  using namespace gothic;
  const Rgb stone = hex("#a39a87");
  const Rgb deep = shade(stone, 0.8);
  const Rgb shadow{0.34, 0.33, 0.31};
  const double hx = t.peripteral ? std::min(std::max(fit.hx, 18.0), 24.0) : std::min(fit.hx, (t.width ? *t.width : 60) / 2);
  const double hz = t.peripteral ? std::min(std::max(fit.hz, 45.0), 56.0) : std::min(fit.hz, 30.0);
  const double r = t.col / 20;
  const double cap = t.col;
  const double ent = cap + t.col * 0.2;
  const double front = -hz;
  const int steps = 8;
  for (int i = 0; i < steps; i++) {
    const double out0 = (steps - i) * (t.podium / steps) * 1.2;
    block(out, -hx - (t.peripteral ? 1.5 : 0) - (t.peripteral ? 0 : 0), hx + (t.peripteral ? 1.5 : 0), front - out0, t.peripteral ? hz + 1.5 : front + 12,
          (i * t.podium) / steps, ((i + 1) * t.podium) / steps, shade(stone, 0.9 + (i % 2) * 0.04));
  }
  const double y0 = t.podium;
  if (t.peripteral) {
    block(out, -hx + 4, hx - 4, front + 5, hz - 4, y0, y0 + ent - 1, deep);                // :46
    const Frame fr = faceFrame(out, Face::mz, front + 5);
    DoorOpts dop; dop.round = false; dop.pediment = true;
    classicalDoor(fr, 0, y0, 5.6, 10.8, stone, hex("#2f3a33"), dop);
    for (double s : {-1.0, 1.0}) {
      const Frame side = faceFrame(out, s < 0 ? Face::mx : Face::px, s * (hx - 4));
      const int n = 17;
      for (int i = 0; i < n; i++) {
        const double z = front + 8 + ((2 * hz - 16) * i) / (n - 1);
        niche(side, z, y0 + 5, 1.5, 7, 0.02, deep, hex("#3d3a34"));
        statue(out, s * (hx - 3.92), y0 + 5.1, z, 4.2, shade(stone, 1.08));
      }
      boxOn(side, front + 5, hz - 4, y0 + 13.6, y0 + 14.1, 0, 0.3, stone);
    }
    for (double s : {-1.0, 1.0}) for (double f : {-1.0, 1.0}) niche(fr, s * (hx - 8) * 0.72 + f * 2, y0 + 3, 1.2, 5, 0.02, deep, hex("#3d3a34"));
  }
  auto colAt = [&](double x, double z, ColumnTier tier = ColumnTier::near) {                // :74
    ColumnOpts o;
    o.order = ColumnOrder::corinthian; o.tier = tier; o.tag = FIXED; o.flutes = tier == ColumnTier::near; o.trim = shade(stone, 1.03);
    classicalColumn(out, x, z, y0, y0 + cap, r, stone, o);
  };
  auto across = [&](int i) { return -hx + 1 + ((2 * hx - 2) * i) / (t.front - 1); };
  for (int i = 0; i < t.front; i++) colAt(across(i), front + 1);
  if (t.peripteral) {
    for (int i = 0; i < t.front; i++) colAt(across(i), hz - 1, ColumnTier::mid);
    const double side = jsRound((t.front * hz) / hx);
    for (int j = 1; j < side - 1; j++) {
      const double z = front + 1 + ((2 * hz - 2) * j) / (side - 1);
      colAt(-hx + 1, z, ColumnTier::mid);
      colAt(hx - 1, z, ColumnTier::mid);
    }
  } else {
    for (int i = 0; i < t.front; i++) colAt(across(i), front + 5, ColumnTier::mid);
    block(out, -hx, hx, front + 9, front + 10, y0, y0 + ent, shadow);
  }
  const double z1 = t.peripteral ? hz : front + 10;                                        // :88
  block(out, -hx, hx, front, z1, y0 + cap, y0 + cap + t.col * 0.07, shade(stone, 1.02));
  block(out, -hx, hx, front, z1, y0 + cap + t.col * 0.07, y0 + cap + t.col * 0.14, stone);
  block(out, -hx - 0.4, hx + 0.4, front - 0.4, z1 + (t.peripteral ? 0.4 : 0), y0 + cap + t.col * 0.14, y0 + ent, shade(stone, 1.05));
  const double rise = hx * 0.36;                                                           // :93
  auto ped = [&](double z, int face) {
    const double b = y0 + ent;
    for (double zz : {z - 1.2, z + 1.2}) {
      const V3 n{0, 0, zz < z ? -1.0 : 1.0};
      out.quad({{{-hx, b, zz}, {hx, b, zz}, {0, b + rise, zz}, {0, b + rise, zz}}}, n, UVQ, stone, FIXED);
    }
    const double len = jsHypot({hx, rise});
    for (double sx : {-1.0, 1.0}) {
      const double nx = (sx * rise) / len;
      const double ny = hx / len;
      out.quad({{{sx * (hx + 0.5), b - 0.2, z - 1.6}, {0, b + rise + 0.5, z - 1.6}, {0, b + rise + 0.5, z + 1.6}, {sx * (hx + 0.5), b - 0.2, z + 1.6}}},
               {nx, ny, 0}, UVQ, shade(stone, 1.06), FIXED);
      out.quad({{{sx * (hx + 0.5), b - 0.2, z - 1.6}, {sx * (hx + 0.5), b - 0.75, z - 1.6}, {0, b + rise - 0.05, z - 1.6}, {0, b + rise + 0.5, z - 1.6}}},
               {0, 0, -1}, UVQ, shade(stone, 0.95), FIXED);
    }
    PedOpts po; po.relief = 19; po.reliefC = shade(stone, 1.08);
    pedimentFront(faceFrame(out, face < 0 ? Face::mz : Face::pz, z + face * 1.2), -hx * 0.96, hx * 0.96, b + 0.02, rise * 0.94, 0.34, shade(stone, 0.96), po);
  };
  ped(front + 0.8, -1);
  if (t.peripteral) {
    ped(hz - 0.8, 1);
    for (double sx : {-1.0, 1.0})
      out.quad({{{sx * hx, y0 + ent, front + 2}, {sx * hx, y0 + ent, hz - 2}, {0, y0 + ent + rise, hz - 2}, {0, y0 + ent + rise, front + 2}}},
               {sx * 0.5, 0.87, 0}, UVQ, hex("#4a5155"), FIXED);
    for (double z : {front + 18, 0.0, hz - 18}) prism(out, 0, z, y0 + ent + rise - 0.2, y0 + ent + rise + 1.1, 4.4, 12, hex("#3f464a"), FIXED, 1.4);
  }
}
}  // namespace temple_front

// :135 The Madeleine: a Corinthian temple, 52 columns on a 7 m podium, the Last Judgement in its pediment.
inline void madeleine(MeshBuilder& out, const Fit& fit) {
  temple_front::temple(out, fit, {true, 8, 20, 6.5, std::nullopt});
}

}  // namespace geo
