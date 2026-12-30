// quickmarks.hpp — port of src/render/quickmarks.ts (BUGS.md #41): a flag over the entrance of every civic building,
// school and museum, a bell tower with its spire at the front of every church, and a hotel's flags on the wall of the
// building it stands in (render/signs.ts buildingIndex / faceFor, ported here as geo::signs). Line-by-line, `// quickmarks.ts:<line>`;
// the TS names are kept. The builder returns the geometry (MeshBuilder); the Godot side makes the part (quickmarks_port.cpp).
#pragma once
#include "profile/flags.hpp"
#include <array>
#include <cmath>
#include <cstdint>
#include <functional>
#include <map>
#include <optional>
#include <regex>
#include <string>
#include <utility>
#include <vector>
#include "landmarks/models.hpp"
#include "jsnum.hpp"
#include "layers.hpp"
#include "package.hpp"
#include "tile.hpp"
#include "signs.hpp"

namespace geo {

// signs.ts:1444 buildingIndex / :1462 faceFor: geo::signs in signs.hpp

namespace quickmarks {

using HeightAt = std::function<double(double, double)>;
using Tri = std::array<double, 3>;

// quickmarks.ts:31 flag(): the pole, out from the wall and up at 35 degrees, and the flag hanging from its end
inline void flag(MeshBuilder& out, double x, double y, double z, double nx, double nz, bool tricolour, bool eu = false,
                 const std::array<Rgb, 3>* own = nullptr) {
  const double L = 3;
  const double tx = x + nx * L * 0.82;
  const double tz = z + nz * L * 0.82;
  const double ty = y + L * 0.57;
  const int steps = 8;
  for (int i = 0; i < steps; i++) {
    const double t = (i + 0.5) / steps;
    box(out, x + (tx - x) * t, y + (ty - y) * t, z + (tz - z) * t, 0.04, 0.04, 0.04, {0.85, 0.85, 0.82}, FIXED);
  }
  const double w = 1.6, h = 1.05;
  const auto uvs = [] { return std::array<V2, 4>{V2{0, 0}, V2{1, 0}, V2{1, 1}, V2{0, 1}}; };
  if (eu) {
    // quickmarks.ts:44 the European flag: blue, its twelve gold stars in a ring
    const double t0 = 1 - w / L;
    const auto at = [&](double t, double dy) -> V3 { return {x + (tx - x) * t, y + (ty - y) * t + dy, z + (tz - z) * t}; };
    out.quad({at(t0, -h), at(1, -h), at(1, 0), at(t0, 0)}, {-nz, 0, nx}, uvs(), {0.0, 0.2, 0.58}, FIXED);
    for (int k = 0; k < 12; k++) {
      const double a = (k / 12.0) * M_PI * 2, tc = t0 + (w / L) * (0.5 + std::cos(a) * 0.3), yc = -h / 2 + std::sin(a) * h * 0.33, d = 0.035;
      const V3 p = at(tc, yc);
      const double ux = (tx - x) / L, uz = (tz - z) / L;
      out.quad({V3{p[0] - ux * d + nx * 0.005, p[1] - d, p[2] - uz * d + nz * 0.005}, V3{p[0] + ux * d + nx * 0.005, p[1] - d, p[2] + uz * d + nz * 0.005},
                V3{p[0] + ux * d + nx * 0.005, p[1] + d, p[2] + uz * d + nz * 0.005}, V3{p[0] - ux * d + nx * 0.005, p[1] + d, p[2] - uz * d + nz * 0.005}},
               {-nz, 0, nx}, uvs(), {1.0, 0.82, 0.0}, FIXED);
    }
    return;
  }
  const std::array<Rgb, 3> blueWhiteRed = {Rgb{0.18, 0.28, 0.62}, Rgb{0.95, 0.95, 0.95}, Rgb{0.82, 0.15, 0.18}};
  const std::array<Rgb, 3> usFlag = {Rgb{0.72, 0.12, 0.16}, Rgb{0.95, 0.95, 0.95}, Rgb{0.72, 0.12, 0.16}};
  const std::array<Rgb, 3> bands = own ? *own : (tricolour ? blueWhiteRed : usFlag);
  for (int b = 0; b < 3; b++) {
    const double t0 = 1 - (w / L) + (b / 3.0) * (w / L);
    const double t1 = 1 - (w / L) + ((b + 1) / 3.0) * (w / L);
    const V3 p0 = {x + (tx - x) * t0, y + (ty - y) * t0, z + (tz - z) * t0};
    const V3 p1 = {x + (tx - x) * t1, y + (ty - y) * t1, z + (tz - z) * t1};
    // Paris's bands are vertical (hoist to fly); the US flag's stripes run along it
    if (tricolour || own) {
      out.quad({V3{p0[0], p0[1] - h, p0[2]}, V3{p1[0], p1[1] - h, p1[2]}, V3{p1[0], p1[1], p1[2]}, V3{p0[0], p0[1], p0[2]}}, {-nz, 0, nx}, uvs(), bands[b], FIXED);
    } else {
      const V3 q0 = {x + (tx - x) * (1 - w / L), y + (ty - y) * (1 - w / L), z + (tz - z) * (1 - w / L)};
      const auto yb = [&](double k) { return -h * (k / 3); };
      out.quad({V3{q0[0], q0[1] + yb(b + 1), q0[2]}, V3{tx, ty + yb(b + 1), tz}, V3{tx, ty + yb(b), tz}, V3{q0[0], q0[1] + yb(b), q0[2]}}, {-nz, 0, nx}, uvs(), bands[b], FIXED);
    }
  }
  if (!tricolour && !own) {
    const V3 q0 = {x + (tx - x) * (1 - w / L), y + (ty - y) * (1 - w / L), z + (tz - z) * (1 - w / L)};
    const V3 mid = {x + (tx - x) * (1 - w / L / 2.2), y + (ty - y) * (1 - w / L / 2.2), z + (tz - z) * (1 - w / L / 2.2)};
    out.quad({V3{q0[0], q0[1] - h * 0.55, q0[2]}, V3{mid[0], mid[1] - h * 0.55, mid[2]}, V3{mid[0], mid[1] + 0.01, mid[2]}, V3{q0[0], q0[1] + 0.01, q0[2]}},
             {-nz, 0, nx}, uvs(), {0.15, 0.2, 0.45}, FIXED);
  }
}

/** a flag of three upright bands with a sign on the middle one: a disc, or a leaf drawn as a lozenge (it is seen from 20 m) */
struct Banded { std::array<Rgb, 3> bands; Rgb sign; double size; int corners; };

/** the national flags beside the two that flag() knows; null: one of those */
inline const Banded* banded(const std::string& national) {
  const Rgb red{0.8, 0.1, 0.14}, white{0.95, 0.95, 0.95};
  static const std::map<std::string, Banded> ALL = {
      {"maple-leaf", {{red, white, red}, red, 0.26, 4}},
      {"sun-disc", {{white, white, white}, {0.74, 0.0, 0.15}, 0.31, 16}}};
  const auto it = ALL.find(national);
  return it == ALL.end() ? nullptr : &it->second;
}

inline void bandedFlag(MeshBuilder& out, const Banded& f, double x, double y, double z, double nx, double nz) {
  flag(out, x, y, z, nx, nz, false, false, &f.bands);
  const double L = 3, w = 1.6, h = 1.05, mid = 1 - w / L / 2;   // as in flag()
  const auto at = [&](double along, double up, double side) -> V3 {
    const double t = mid + along / L;
    return {x + nx * L * 0.82 * t - nz * side, y + L * 0.57 * t - h / 2 + up, z + nz * L * 0.82 * t + nx * side};
  };
  for (double side : {-0.01, 0.01})
    for (int k = 0; k < f.corners; k += 2) {
      const auto rim = [&](int i) { const double a = i * 2 * M_PI / f.corners; return at(std::cos(a) * f.size, std::sin(a) * f.size, side); };
      out.quad({at(0, 0, side), rim(k), rim(k + 1), rim(k + 2)}, {-nz * (side < 0 ? -1 : 1), 0, nx * (side < 0 ? -1 : 1)},
               {V2{0, 0}, V2{1, 0}, V2{1, 1}, V2{0, 1}}, f.sign, FIXED);
    }
}

// quickmarks.ts:70 GUESTS: a hotel's third flag, Italy, Belgium, Ireland
inline const std::array<std::array<Rgb, 3>, 3>& guests() {
  static const std::array<std::array<Rgb, 3>, 3> G = {{
      {Rgb{0.0, 0.55, 0.27}, Rgb{0.95, 0.95, 0.95}, Rgb{0.8, 0.13, 0.17}},
      {Rgb{0.08, 0.08, 0.08}, Rgb{0.98, 0.85, 0.15}, Rgb{0.86, 0.15, 0.18}},
      {Rgb{0.08, 0.6, 0.35}, Rgb{0.95, 0.95, 0.95}, Rgb{0.98, 0.52, 0.15}},
  }};
  return G;
}

// quickmarks.ts:134 (`/\bh[oô]tel\b/i` and not `/h[oô]tel (de ville|des ventes|de police|particulier)/i`): the name is folded to
// ASCII with ô (C3 B4 / C3 94) as one non-word byte, which is how the JS regex sees it (\b is ASCII word boundary there too).
inline bool isHotelName(const std::string& name) {
  std::string t;
  for (size_t i = 0; i < name.size(); i++) {
    const unsigned char c = (unsigned char)name[i];
    if (c == 0xC3 && i + 1 < name.size() && ((unsigned char)name[i + 1] == 0xB4 || (unsigned char)name[i + 1] == 0x94)) { t.push_back('\x01'); i++; }
    else t.push_back((c >= 'A' && c <= 'Z') ? (char)(c + 32) : (char)c);
  }
  static const std::regex hotel("\\bh[o\x01]tel\\b"), civic("h[o\x01]tel (de ville|des ventes|de police|particulier)");
  return std::regex_search(t, hotel) && !std::regex_search(t, civic);
}

// quickmarks.ts:112 — Math.imul(Math.round(x*10) ^ Math.round(z*10), 2654435761) >>> 0
inline uint32_t poiHash(double x, double z) {
  const int32_t a = toInt32(jsRound(x * 10)) ^ toInt32(jsRound(z * 10));
  return (uint32_t)imul((double)a, 2654435761.0);
}

// quickmarks.ts:81 quickMarksLayer.build(near): the marks of one tile.
inline MeshBuilder build(const Near& near, const HeightAt& heightAt, const profile::Flags& flags) {
  MeshBuilder out;
  const bool tricolour = flags.national == "tricolour";
  const Banded* own = banded(flags.national);
  if (flags.hotels) {
    std::optional<signs::BuildingIndex> index;
    for (const PackedPoi& p : near.tile->pois) {
      if (p.kind != "service" || p.name.empty() || !isHotelName(p.name)) continue;
      if (!index) index = signs::buildingIndex(near.tile->buildings);
      const auto s = signs::faceFor(p, *index);
      if (!s) continue;
      const double g = heightAt(s->x, s->z);
      const double ax = -s->nz, az = s->nx;
      const uint32_t h = poiHash(p.x, p.z);
      for (int i = 0; i < 3; i++) {
        const double o = (i - 1) * 1.7;
        flag(out, s->x + s->nx * 0.1 + ax * o, g + 4.3, s->z + s->nz * 0.1 + az * o, s->nx, s->nz, tricolour, i == 1 && flags.european,
             i == 2 ? &guests()[h % guests().size()] : nullptr);
      }
    }
  }
  // quickmarks.ts:124 the landmark's building: the last one with its id (a JS Map keeps the last duplicate)
  std::map<double, const PackedBuilding*> byId;
  for (const PackedBuilding& b : near.tile->buildings) byId[b.id] = &b;
  for (const PackedLandmark& l : near.tile->landmarks) {
    auto it = byId.find(l.id);
    // a manifest landmark took its building away (replaced) — it has its own model
    if (it == byId.end() || (it->second->minHeight ? *it->second->minHeight : 0) > 1) continue;
    const PackedBuilding& b = *it->second;
    const auto& f = l.frontage;
    const double g = heightAt(f.x, f.z);
    const double levels = b.levels ? *b.levels : 0;
    const double eaves = b.height ? *b.height : (levels != 0 ? levels * 3.3 : 12);
    // quickmarks.ts:137 Paris's flags are not everywhere: every civic building flies the tricolour with the EU flag beside it
    const bool some = (uint32_t)imul(l.id, 2654435761.0) % 5 < 2;
    if (l.kind == "civic" || ((l.kind == "school" || l.kind == "museum") && (flags.everySchool || some))) {
      if (own) bandedFlag(out, *own, f.x + f.nx * 0.1, g + std::min(eaves - 2, 8.5), f.z + f.nz * 0.1, f.nx, f.nz);
      else flag(out, f.x + f.nx * 0.1, g + std::min(eaves - 2, 8.5), f.z + f.nz * 0.1, f.nx, f.nz, tricolour);
      if (flags.european && l.kind == "civic") {
        const double ax = -f.nz * 2.2, az = f.nx * 2.2;
        flag(out, f.x + f.nx * 0.1 + ax, g + std::min(eaves - 2, 8.5), f.z + f.nz * 0.1 + az, f.nx, f.nz, tricolour, true);
      }
    } else if (l.kind == "church") {
      // quickmarks.ts:150 a bell tower at the front, inside the footprint, its spire in slate
      const std::vector<XZ> ring = unpackPoints(b.ring);
      double x0 = INFINITY, x1 = -INFINITY, z0 = INFINITY, z1 = -INFINITY;
      for (const XZ& q : ring) { x0 = std::min(x0, q.x); x1 = std::max(x1, q.x); z0 = std::min(z0, q.z); z1 = std::max(z1, q.z); }
      const double size = std::max(4.5, std::min(9.0, std::min(std::min(x1 - x0, z1 - z0) * 0.4, f.len * 0.4)));
      const double cx = f.x - f.nx * (size / 2 + 0.2);
      const double cz = f.z - f.nz * (size / 2 + 0.2);
      double base = INFINITY;
      for (const auto& uv : std::array<std::array<double, 2>, 4>{{{-1, -1}, {1, -1}, {1, 1}, {-1, 1}}})
        base = std::min(base, heightAt(cx + uv[0] * size / 2, cz + uv[1] * size / 2));
      base -= 0.3;
      const double top = base + std::max(eaves + 10, 24.0);
      const Rgb stone = {0.8, 0.76, 0.67};
      const Rgb slate = {0.4, 0.43, 0.46};
      prism(out, cx, cz, base, top, size * 0.71, 4, stone, FIXED);
      // the belfry openings, dark, on each face near the top
      for (int k = 0; k < 4; k++) {
        const double a = (k / 4.0) * M_PI * 2;
        box(out, cx + std::sin(a) * size * 0.51, top - 3.2, cz + std::cos(a) * size * 0.51,
            std::fabs(std::cos(a)) * size * 0.18 + 0.05, 1.8, std::fabs(std::sin(a)) * size * 0.18 + 0.05, {0.18, 0.18, 0.2}, FIXED);
      }
      prism(out, cx, cz, top, top + 0.6, size * 0.78, 4, {0.72, 0.68, 0.6}, FIXED);
      prism(out, cx, cz, top + 0.6, top + 0.6 + size * 2.1, size * 0.62, 8, slate, FIXED, 0.08);
      // the cross
      box(out, cx, top + 0.6 + size * 2.1 + 0.9, cz, 0.06, 0.9, 0.06, {0.8, 0.66, 0.3}, FIXED);
      box(out, cx, top + 0.6 + size * 2.1 + 1.2, cz, 0.4, 0.06, 0.06, {0.8, 0.66, 0.3}, FIXED);
    }
  }
  return out;
}

}  // namespace quickmarks
}  // namespace geo
