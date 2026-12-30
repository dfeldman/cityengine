// lmT23: sf/tea-garden-landscape.ts (teaGardenLandscape). Line-by-line; `// tea-garden-landscape.ts:N`. Names in geo::lmt23_tea_landscape_ts.
// MeshBuilder.water (the waterfall sheets and splashes) and MeshBuilder.plants (every `rock(...)` and `out.plants.push`) are filled; the plant tables are generated
// (runtime/tools/gen-tea-garden-layout.ts) with the geometry ones.
#pragma once
#include <functional>
#include <map>
#include <string>
#include "sf_lmt23_tea_kit.hpp"
#include "sf_lmt23_tea_layout.hpp"

namespace geo {
namespace lmt23_tea_landscape_ts {
using namespace lmt23_tea_layout_ts;
using lmt23_tea_layout_ts::Pt;  // hides geo::Pt from headers included earlier (Godot include order)

using LP = std::array<double, 2>;
inline const double MIDX = -5110, MIDZ = -2530;  // :44
inline LP L(double x, double z) { return {x - MIDX, z - MIDZ}; }

// :47
inline double h1(double a, double b) { const double v = jsSin(a * 127.1 + b * 311.7) * 43758.5453; return v - std::floor(v); }
inline Rgb shade(const Rgb& c, double k) { return {c[0] * k, c[1] * k, c[2] * k}; }

inline const Rgb CLIPPED{0.17, 0.27, 0.1}, FUJI_GREEN{0.12, 0.19, 0.06}, DRAGON_GREEN{0.15, 0.26, 0.1};  // :51
inline const Rgb MOSS{0.13, 0.23, 0.07}, PAD{0.07, 0.16, 0.05}, WATER{0.13, 0.2, 0.22};
inline const Rgb ROCKS[4] = {{0.26, 0.25, 0.23}, {0.22, 0.22, 0.2}, {0.29, 0.28, 0.25}, {0.2, 0.22, 0.18}};  // :60

inline V3 sub(const V3& a, const V3& b) { return {a[0] - b[0], a[1] - b[1], a[2] - b[2]}; }  // :63
inline V3 cross(const V3& a, const V3& b) { return {a[1] * b[2] - a[2] * b[1], a[2] * b[0] - a[0] * b[2], a[0] * b[1] - a[1] * b[0]}; }

// :70 a lump: an ellipsoid (or its upper half) with its radius jittered per vertex
inline void lump(MeshBuilder& out, double cx, double cy, double cz, double rx, double ry, double rz, double seed,
                 const Rgb& c, double tag, double noise, int segs = 8, int rings = 4, bool half = false, double squash = 0) {
  std::vector<std::vector<V3>> v;
  for (int i = 0; i <= rings; i++) {
    const double lat = half ? ((double)i / rings) * (M_PI / 2) : -M_PI / 2 + ((double)i / rings) * M_PI;
    std::vector<V3> row;
    for (int j = 0; j < segs; j++) {
      const double lon = ((double)j / segs) * M_PI * 2;
      const bool pole = i == rings || (!half && i == 0);
      const double k = pole ? 1 : 1 + noise * (h1(seed + i * 13.1, j * 7.7) - 0.5) * 2;
      const double sy = jsSin(lat) > 0 ? jsSin(lat) * (1 - squash) + squash * std::pow(jsSin(lat), 0.4) : jsSin(lat);
      const double ck = pole ? 1 : 1 + noise * 0.5 * (h1(seed + j, i) - 0.5);
      row.push_back({cx + jsCos(lat) * jsCos(lon) * rx * k, cy + sy * ry * ck, cz + jsCos(lat) * jsSin(lon) * rz * k});
    }
    v.push_back(row);
  }
  for (int i = 0; i < rings; i++) {
    for (int j = 0; j < segs; j++) {
      const V3 a = v[i][j], b = v[i][(j + 1) % segs], d = v[i + 1][j], e = v[i + 1][(j + 1) % segs];
      V3 n = cross(sub(e, a), sub(d, b));
      const V3 m{(a[0] + e[0]) / 2 - cx, (a[1] + e[1]) / 2 - cy, (a[2] + e[2]) / 2 - cz};
      if (n[0] * m[0] + n[1] * m[1] + n[2] * m[2] < 0) n = {-n[0], -n[1], -n[2]};
      double len = jsHypot({n[0], n[1], n[2]});
      if (len == 0) len = 1;
      const double k = 0.82 + 0.3 * ((double)i / rings) + 0.08 * (h1(seed, i * segs + j) - 0.5);
      out.quad({a, b, e, d}, {n[0] / len, n[1] / len, n[2] / len}, UVQ, shade(c, k), tag);
    }
  }
}

struct Waterfall { std::function<LP(double, double)> at; std::vector<double> level; };

// :106
TUNE(bool, LONG_BRIDGE, false);
inline void teaGardenLandscape(MeshBuilder& out, const Fit& fit) {
  const auto g = [&](double x, double z) -> double { return fit.groundAt ? fit.groundAt(x, z) : 0.0; };
  const double ROCK = surfaceTag("rock");
  // :116 a stone: one of the rock library's boulders (render/plants.ts rock:<species>), h metres tall, bedded by its own buried base; `y`: stand at this level
  static const char* const ROCK_SPECIES[5] = {"rock:mossy", "rock:mossy", "rock:grey", "rock:lichen", "rock:dark"};
  const auto rock = [&](double x, double z, double r, double hh, double seed, double /*_sink*/ = 0.35, bool hasY = false, double y = 0) {
    PlantReq q; q.x = x; q.z = z; q.species = ROCK_SPECIES[(int)std::floor(h1(seed, 5) * 5) % 5]; q.h = jsMax(0.3, (r + hh) * 0.7); q.spin = h1(seed, 6) * M_PI * 2;
    if (hasY) { q.hasDy = true; q.dy = y - g(x, z); }
    out.plants.push_back(q);
  };
  const auto plantAt = [&](double x, double z, const char* species, double h, double spin, bool hasY = false, double dy = 0) {
    PlantReq q; q.x = x; q.z = z; q.species = species; q.h = h; q.spin = spin; q.hasDy = hasY; q.dy = dy; out.plants.push_back(q);
  };
  const auto standing = [&](double x, double z, double hh, double bearing, double seed) {
    const double y = g(x, z);
    const double tilt = 0.12 * hh;
    lump(out, x + jsSin(bearing) * tilt * 0.5, y + hh * 0.3, z + jsCos(bearing) * tilt * 0.5, hh * 0.32, hh * 0.62, hh * 0.22, seed, ROCKS[((long long)seed + 1) % 4], ROCK, 0.3, 6, 3);
  };
  const auto rockGroup = [&](double x, double z, double bearingDeg, double scale, double seed) {
    const double b = (bearingDeg * M_PI) / 180;
    const double ux = jsSin(b), uz = jsCos(b), nx = -uz, nz = ux;
    standing(x, z, 1.35 * scale, b, seed);
    rock(x + ux * 0.9 * scale + nx * 0.5 * scale, z + uz * 0.9 * scale + nz * 0.5 * scale, 0.55 * scale, 0.42 * scale, seed + 1, 0.3);
    rock(x - ux * 0.5 * scale + nx * 1.0 * scale, z - uz * 0.5 * scale + nz * 1.0 * scale, 0.45 * scale, 0.3 * scale, seed + 2, 0.35);
    rock(x - nx * 0.8 * scale, z - nz * 0.8 * scale, 0.28 * scale, 0.2 * scale, seed + 3, 0.4);
  };
  // :143 a pond's water level
  std::map<std::string, double> levels;
  for (const auto& pr : PONDS) {
    double lv = 0;
    bool first = true;
    for (const auto& p : pr.second) { const LP l = L(p[0], p[1]); const double gv = g(l[0], l[1]); lv = first ? gv : jsMin(lv, gv); first = false; }
    levels[pr.first] = lv;
  }
  const auto pondAt = [&](double cx, double cz) -> std::string {
    std::string best = "main";
    double bd = INFINITY;
    for (const auto& pr : PONDS) {
      double sx = 0, sz = 0;
      for (const auto& p : pr.second) { sx += p[0]; sz += p[1]; }
      const double d = jsHypot({sx / pr.second.size() - cx, sz / pr.second.size() - cz});
      if (d < bd) { bd = d; best = pr.first; }
    }
    return best;
  };

  // :140 the cloud-pruned pines, and the little ones on Waterfall Hill: the library's niwaki
  for (const auto* tab : {&PINES, &DWARF_PINES}) for (const N5& r : *tab) {
    const LP xz = L(r.a, r.b);
    plantAt(xz[0], xz[1], "niwaki", r.c, (std::fmod(r.e, 360)) * (M_PI / 180));
  }
  for (const N4& r : NIWAKI2) { const LP xz = L(r.a, r.b); plantAt(xz[0], xz[1], "niwaki", r.c, r.d * (M_PI / 180)); }
  // :155 the individual plants: hero, karikomi, mondo grass
  for (const S5& r : HERO) { const LP xz = L(r.cx, r.cz); plantAt(xz[0], xz[1], r.species, r.hh, r.spin * (M_PI / 180)); }
  for (const N4& r : KARIKOMI) { const LP xz = L(r.a, r.b); plantAt(xz[0], xz[1], "karikomi", r.c, r.d * (M_PI / 180)); }
  for (const N3& r : MONDO) { const LP xz = L(r.a, r.b); plantAt(xz[0], xz[1], "mondo_grass", r.c, h1(r.a + 9, r.b) * M_PI * 2); }
  // :169 the canopy and the floor
  for (const S5& r : TALL) { const LP xz = L(r.cx, r.cz); plantAt(xz[0], xz[1], r.species, r.hh, r.spin * (M_PI / 180)); }
  for (const N4& r : BOULDERS) { const LP xz = L(r.a, r.b); rock(xz[0], xz[1], r.c * 0.8, r.c * 0.6, r.d); }
  for (const S4& r : FILL) { const LP xz = L(r.cx, r.cz); plantAt(xz[0], xz[1], r.species, r.hh, h1(r.cx + 11, r.cz) * M_PI * 2); }
  // :178 the plant library's: dwarf pines and junipers, azaleas, irises, ferns, reeds
  for (const S4& r : DWARF) { const LP xz = L(r.cx, r.cz); plantAt(xz[0], xz[1], r.species, r.hh, h1(r.cx, r.cz) * M_PI * 2); }
  for (const N3& r : AZALEAS) { const LP xz = L(r.a, r.b); plantAt(xz[0], xz[1], "azalea", r.c, h1(r.a + 1, r.b) * M_PI * 2); }
  for (const N3& r : IRIS) { const LP xz = L(r.a, r.b); plantAt(xz[0], xz[1], "japanese_iris", r.c, h1(r.a + 2, r.b) * M_PI * 2); }
  for (const S4& r : FERNS) { const LP xz = L(r.cx, r.cz); plantAt(xz[0], xz[1], r.species, r.hh, h1(r.cx + 3, r.cz) * M_PI * 2); }
  for (const S4& r : REEDS) { const LP xz = L(r.cx, r.cz); plantAt(xz[0], xz[1], r.species, r.hh, h1(r.cz, r.cx) * M_PI * 2); }
  // :217 clipped azalea domes: the green ones are modelled
  for (const auto& d : DOMES) {
    const LP xz = L(d.cx, d.cz);
    const double x = xz[0], z = xz[1];
    if (std::string(d.c) != "green") { plantAt(x, z, "azalea", jsMax(0.6, d.hh * 1.2), h1(d.cx + 5, d.cz) * M_PI * 2); continue; }
    lump(out, x, g(x, z) - 0.12, z, d.r, d.hh, d.r * (0.85 + 0.25 * h1(d.cx, d.cz)), jsRound(d.cx * 7 + d.cz), CLIPPED, 0, 0.05, 8, 3, true, 0.2);
  }
  for (const N5& r : POND_ROCKS) { const LP xz = L(r.a, r.b); rock(xz[0], xz[1], r.c, r.d, r.e); }  // :222
  for (const auto& rg : ROCK_GROUPS) { const LP xz = L(rg.cx, rg.cz); rockGroup(xz[0], xz[1], rg.bearing, rg.scale, (double)((long long)jsRound(rg.cx + rg.cz * 3) & 0xffff)); }

  // :226 the islands
  for (const auto& is : ISLANDS) {
    const LP xz = L(is.cx, is.cz);
    const double x = xz[0], z = xz[1];
    const double r = is.r;
    const double lv = levels[pondAt(is.cx, is.cz)];
    const double seed = (double)((long long)jsRound(is.cx * 3 + is.cz) & 0xffff);
    const bool tortoise = std::string(is.kind) == "tortoise";
    const double rise = tortoise ? 0.4 : 0.55;
    lump(out, x, lv - 0.25, z, r, rise + 0.25, r * (tortoise ? 0.7 : 0.9), seed, MOSS, 0, 0.08, 10, 3, true, 0.3);
    const int nn = tortoise ? 5 : 7;
    for (int k = 0; k < nn; k++) {  // :236 stones round its waterline
      const double a = ((double)k / nn) * M_PI * 2 + h1(seed, k) * 0.5;
      const double rr = r * (0.85 + 0.15 * h1(seed, k + 9));
      const double rs = (tortoise ? 0.3 : 0.4) + 0.2 * h1(seed, k + 20);
      rock(x + jsSin(a) * rr, z + jsCos(a) * rr * (tortoise ? 0.7 : 0.9), rs, rs * 0.8, seed + k, 0.5, true, lv + 0.05);
    }
    if (tortoise) {
      standing(x + r * 1.05, z, 0.55, M_PI / 2, seed + 50);
      plantAt(x - r * 0.3, z + r * 0.2, "niwaki", 1.7, 3.5, true, lv + rise - 0.05 - g(x - r * 0.3, z + r * 0.2));
    } else {
      plantAt(x + r * 0.45, z - r * 0.3, "niwaki", 2.6, 2.6, true, lv + rise - 0.05 - g(x + r * 0.45, z - r * 0.3));
      lump(out, x - r * 0.4, lv + rise - 0.1, z + r * 0.35, 0.7, 0.45, 0.6, seed + 70, CLIPPED, 0, 0.06, 7, 2, true, 0.3);
    }
  }
  // :249 lily pads
  for (const auto& pd : PADS) {
    const LP xz = L(pd.cx, pd.cz);
    const double x = xz[0], z = xz[1];
    const double y = levels[pondAt(pd.cx, pd.cz)] + 0.04;
    const double a = h1(pd.cx, pd.cz) * M_PI * 2, c = jsCos(a) * pd.r, s = jsSin(a) * pd.r;
    const double k = 0.9 + 0.2 * h1(pd.cz, pd.cx);
    out.quad({V3{x + c, y, z + s}, V3{x - s * 0.9, y, z + c * 0.9}, V3{x - c, y, z - s}, V3{x + s * 0.9, y, z - c * 0.9}}, {0, 1, 0}, UVQ, shade(PAD, k), 0);
  }
  // :259 the Mt Fuji hedge
  {
    const LP xz = L(FUJI[0], FUJI[1]);
    const double x = xz[0], z = xz[1];
    const double y = g(x, z) - 0.35;
    prism(out, x, z, y, y + 2.55, 2.9, 18, FUJI_GREEN, 0, 1.05);
    prism(out, x, z, y + 2.55, y + 2.95, 1.05, 18, shade(FUJI_GREEN, 1.12), 0, 0.6);
    for (const N5& r : FUJI_ROCKS) { const LP q = L(r.a, r.b); rock(q[0], q[1], r.c, r.d, r.e, 0.3); }  // :265
  }
  // :265 the dragon hedges
  const auto dragon = [&](const Pt& from, const Pt& to, double winds, double seed) {
    const LP a = L(from[0], from[1]), b = L(to[0], to[1]);
    const double ax = a[0], az = a[1], bx = b[0], bz = b[1];
    const double len = jsHypot({bx - ax, bz - az}), nx = -(bz - az) / len, nz = (bx - ax) / len;
    const int n = (int)jsRound(len / 0.6);
    for (int i = 0; i <= n; i++) {
      const double t = (double)i / n;
      const double w = jsSin(t * M_PI * 2 * winds) * 0.8;
      const double x = ax + (bx - ax) * t + nx * w, z = az + (bz - az) * t + nz * w;
      const double hh = 0.85 + 0.45 * std::fabs(jsSin(t * M_PI * (winds + 1))) + (t > 0.88 ? (t - 0.88) * 7 : 0);
      lump(out, x, g(x, z) - 0.1, z, 0.64, hh, 0.64, seed + i * 17, DRAGON_GREEN, 0, 0.04, 8, 3, true, 0.2);
    }
  };
  dragon(DRAGON[0], DRAGON[1], 2, 0);
  dragon(DRAGON2[0], DRAGON2[1], 1, 500);
  for (const N4& r : BAMBOO) { const LP xz = L(r.a, r.b); plantAt(xz[0], xz[1], "bamboo", r.c, std::fmod(r.d, 360) * (M_PI / 180)); }  // :270 the library's culms

  // :290 a waterfall
  const auto waterfall = [&](const Pt& top, const Pt& foot, const std::string& pond, const std::vector<double>& cuts, double seed, bool grand) -> Waterfall {
    const LP tp = L(top[0], top[1]), fp = L(foot[0], foot[1]);
    const double tx = tp[0], tz = tp[1], fx = fp[0], fz = fp[1];
    const double len = jsHypot({fx - tx, fz - tz}), ux = (fx - tx) / len, uz = (fz - tz) / len, nx = -uz, nz = ux;
    const auto at = [=](double t, double side) -> LP { return {tx + ux * len * t + nx * side, tz + uz * len * t + nz * side}; };
    const double W = 0.55;
    std::vector<double> level;
    for (size_t k = 0; k < cuts.size(); k++) { const LP a = at(cuts[k], 0); level.push_back(k == cuts.size() - 1 ? levels[pond] : g(a[0], a[1]) + 0.08); }
    for (size_t k = 1; k < level.size(); k++) level[k] = jsMin(level[k], level[k - 1] - 0.05);
    for (size_t k = 0; k + 1 < cuts.size(); k++) {
      const double t0 = cuts[k], t1 = cuts[k + 1], y = level[k + 1];
      if (k == cuts.size() - 2) {  // :288 the last reach: off the lip down into the pond, MOVING water, a splash where it lands
        const LP a = at(t0, -W * 0.8), b = at(t0, W * 0.8), f = at(t1 + 0.04, 0);
        out.water.push_back(water::sheetF({a[0], level[k], a[1]}, {b[0], level[k], b[1]}, 0.6, level[k] - y - 0.02));
        out.water.push_back(water::splashF({f[0], y + 0.03, f[1]}, 1.0));
        continue;
      }
      const LP p0 = at(t0, -W), p1 = at(t1, -W), p2 = at(t1, W), p3 = at(t0, W);
      out.quad({V3{p0[0], y, p0[1]}, V3{p1[0], y, p1[1]}, V3{p2[0], y, p2[1]}, V3{p3[0], y, p3[1]}}, {0, 1, 0}, UVQ, WATER, 0);
      {  // :299 the drop off this ledge's lip, down to the next: a moving sheet, a splash in the pool below
        const double yb = level[k + 2];
        const LP a = at(t1, -W * 0.8), b = at(t1, W * 0.8), f = at(t1 + 0.05, 0);
        out.water.push_back(water::sheetF({a[0], y, a[1]}, {b[0], y, b[1]}, 0.4, y - yb - 0.02));
        out.water.push_back(water::splashF({f[0], yb + 0.03, f[1]}, 0.7));
      }
      for (const double sd : {-1.0, 1.0}) {  // :309 rocks at every lip
        const LP rr = at(t1, sd * (W + 0.35));
        rock(rr[0], rr[1], 0.55, 0.5, seed + k * 7 + (sd > 0 ? 3 : 0), 0.3, true, y - 0.1);
      }
    }
    {  // :316 the banks: rocks the length of it, larger at the top (Waterfall Hill's is walled in boulders)
      const int nb = (int)jsMax(4, jsRound(len / 1.1));
      const double big = grand ? 1.2 : 1;
      for (int i = 0; i <= nb; i++) {
        const double t = (double)i / nb;
        for (const double sd : {-1.0, 1.0}) {
          const LP rp = at(t, sd * (W + 0.55 + 0.3 * h1(i, sd)));
          const double r = (0.75 - 0.35 * t + 0.2 * h1(sd, i)) * big;
          rock(rp[0], rp[1], r, r * 0.8, seed + 400 + i * 2 + (sd > 0 ? 1 : 0), 0.3);
          if (grand && i % 2 == 1) {
            const LP qp = at(t + 0.04, sd * (W + 1.9 + 0.4 * h1(i + 9, sd)));
            const double q = (0.9 - 0.3 * t + 0.25 * h1(sd + 3, i)) * big;
            rock(qp[0], qp[1], q, q * 0.9, seed + 500 + i * 2 + (sd > 0 ? 1 : 0), 0.3);
          }
        }
      }
    }
    if (grand) {  // :327 the clipped pines leaning in over the chute, and the karikomi ball under the lower one
      const double pn[3][4] = {{0.22, -1, 3.1, 40}, {0.7, 1, 2.7, 230}, {0.48, 1, 2.3, 300}};
      for (int i = 0; i < 3; i++) { const LP pp = at(pn[i][0], pn[i][1] * (W + 3.1)); plantAt(pp[0], pp[1], "niwaki", pn[i][2], pn[i][3] * (M_PI / 180)); }
      const LP kp = at(0.9, -(W + 2.6));
      plantAt(kp[0], kp[1], "karikomi", 0.95, 1.2);
    }
    for (int k = 0; k < 3; k++) { const LP rr = at(-0.08, (k - 1) * 0.9); rock(rr[0], rr[1], 0.8, 0.75, seed + 450 + k, 0.25); }  // :337 the spring: a heap of stones
    // :346 the spring: the standing stone (the rocks are plants)
    const LP s = at(-0.2, 0.3);
    standing(s[0], s[1], 1.5, jsAtan2(ux, uz), seed + 460);
    return {at, level};
  };
  const auto hill = waterfall(FALL.top, FALL.foot, "main", {0, 0.32, 0.62, 0.86, 1}, 0, true);
  waterfall(FALL2.top, FALL2.foot, "teahouse", {0, 0.45, 0.8, 1}, 1000, false);
  // :357 the stepping stones
  {
    const double dx = -0.555, dz = -0.832;
    const LP c = hill.at(0.67, 0);
    const double cx = c[0], cz = c[1], y = hill.level[3] + 0.1;
    for (int k = -2; k <= 2; k++) {
      const double x = cx + dx * k * 0.75, z = cz + dz * k * 0.75;
      lump(out, x, y, z, 0.42, 0.09, 0.36, 700 + k, ROCKS[(k + 2) % 4], ROCK, 0.15, 6, 2);
    }
  }
  // :369 the brick terrace
  {
    const LP xz = L(TERRACE.x, TERRACE.z);
    const double x = xz[0], z = xz[1];
    const double b = (TERRACE.bearing * M_PI) / 180, ux = jsSin(b), uz = jsCos(b), nx = uz, nz = -ux;
    const double y = jsMax(jsMax(g(x, z), g(x + ux * 3, z + uz * 3)), g(x - ux * 3, z - uz * 3)) + 0.12;
    const Rgb BRICK{0.42, 0.26, 0.2}, BRICK_DK{0.36, 0.22, 0.17};
    const auto c = [&](double a, double s) -> V3 { return {x + ux * a + nx * s, y, z + uz * a + nz * s}; };
    out.quad({c(-3, -5.5), c(3.2, -5.5), c(3.2, 5.5), c(-3, 5.5)}, {0, 1, 0}, UVQ, BRICK, surfaceTag("brick"));
    const double fx = x + ux * 3.2, fz = z + uz * 3.2;
    const double yf = jsMin(jsMin(g(fx - nx * 5.5, fz - nz * 5.5), g(fx + nx * 5.5, fz + nz * 5.5)), g(fx, fz)) - 0.3;
    out.quad({V3{fx - nx * 5.5, yf, fz - nz * 5.5}, V3{fx + nx * 5.5, yf, fz + nz * 5.5}, V3{fx + nx * 5.5, y, fz + nz * 5.5}, V3{fx - nx * 5.5, y, fz - nz * 5.5}}, {ux, 0, uz}, UVQ, BRICK_DK, surfaceTag("brick"));
    for (const double sd : {-1.0, 1.0}) strut(out, {fx - nx * 5.5 * sd, y + 0.4, fz - nz * 5.5 * sd}, {fx - nx * 2.4 * sd, y + 0.4, fz - nz * 2.4 * sd}, 0.25, 0.4, BRICK_DK);
    for (const double sd : {-1.0, 1.0}) box(out, fx + nx * 2.4 * sd, y + 0.35, fz + nz * 2.4 * sd, 0.25, 0.35, 0.25, BRICK_DK, 0);
  }
  // :385 the Long Bridge. (port) off: the mapped footbridge in the same place is drawn, as a tea-arch on its banks (data/bridges-sf.txt), and this one stood half a metre over them
  if (LONG_BRIDGE) {
    const LP A = L(-5109.4, -2525.4), Bp = L(-5122.2, -2540.0);
    const double ax = A[0], az = A[1], bx = Bp[0], bz = Bp[1];
    const double dx = bx - ax, dz = bz - az, len = jsHypot({dx, dz}), nx = -dz / len, nz = dx / len, w = 0.9;
    const double y0 = jsMax(g(ax, az), g(bx, bz)) + 0.5;
    const Rgb HINOKI{0.62, 0.48, 0.32}, DARKWOOD{0.3, 0.22, 0.15};
    const int N = 8;
    const auto P = [&](double t, double s, double up) -> V3 { return {ax + dx * t + nx * s, y0 + up + 0.35 * jsSin(M_PI * t), az + dz * t + nz * s}; };
    for (int i = 0; i < N; i++) {
      const double t0 = (double)i / N, t1 = (double)(i + 1) / N;
      out.quad({P(t0, -w, 0), P(t1, -w, 0), P(t1, w, 0), P(t0, w, 0)}, {0, 1, 0}, UVQ, HINOKI, surfaceTag("clapboard"));
      for (const double s : {-1.0, 1.0}) {
        strut(out, P(t0, w * s, 0.9), P(t1, w * s, 0.9), 0.06, 0.06, DARKWOOD);
        strut(out, P(t0, w * s, 0.45), P(t1, w * s, 0.45), 0.04, 0.04, DARKWOOD);
        const V3 q = P(t0, w * s, 0.45);
        box(out, q[0], q[1], q[2], 0.06, 0.45, 0.06, DARKWOOD, 0);
      }
    }
    for (int i = 1; i < N; i += 2) for (const double s : {-1.0, 1.0}) {
      const V3 p = P((double)i / N, w * 0.8 * s, 0);
      strut(out, {p[0], p[1], p[2]}, {p[0], g(p[0], p[2]) - 0.5, p[2]}, 0.1, 0.1, DARKWOOD);
    }
  }
  // :411 the stream
  {
    const LP A = L(STREAM[0][0], STREAM[0][1]), Bp = L(STREAM[1][0], STREAM[1][1]);
    const double ax = A[0], az = A[1], bx = Bp[0], bz = Bp[1];
    const double len = jsHypot({bx - ax, bz - az}), nx = -(bz - az) / len, nz = (bx - ax) / len;
    const int n = (int)jsMax(2, jsRound(len / 0.8));
    double prev = INFINITY;
    struct S { double x, z, y; };
    std::vector<S> pts;
    for (int i = 0; i <= n; i++) {
      const double t = (double)i / n, x = ax + (bx - ax) * t, z = az + (bz - az) * t;
      const double y = jsMin(prev, g(x, z) + 0.06);
      prev = y;
      pts.push_back({x, z, y});
    }
    const double W = 0.7;
    for (int i = 0; i < n; i++) {
      const S a = pts[i], b = pts[i + 1];
      out.quad({V3{a.x - nx * W, a.y, a.z - nz * W}, V3{b.x - nx * W, b.y, b.z - nz * W}, V3{b.x + nx * W, b.y, b.z + nz * W}, V3{a.x + nx * W, a.y, a.z + nz * W}}, {0, 1, 0}, UVQ, WATER, 0);
      for (const double sd : {-1.0, 1.0}) if (h1(i, sd) < 0.6) rock(a.x + nx * sd * (W + 0.25), a.z + nz * sd * (W + 0.25), 0.3 + 0.2 * h1(sd, i), 0.25, 500 + i * 2 + (sd > 0 ? 1 : 0), 0.4);  // :417
    }
  }
}

}  // namespace lmt23_tea_landscape_ts
}  // namespace geo
