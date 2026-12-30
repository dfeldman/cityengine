// landmarks/paris/batch4/hotels.ts — Batch 4's museums in their hotels (Cernuschi, Camondo, Biron, Balzac, Vie romantique, Moreau,
// Bourdelle, Zadkine, La Roche), line-by-line. `// hotels.ts:N` tags. Public: geo::batch4_hotels; file-local: geo::batch4_hotels_ts.
// Side channels: none. Math.sin/cos/atan2/hypot via js_trig/js_atrig/jsnum.
#pragma once
#include <algorithm>
#include <array>
#include <cmath>
#include <functional>
#include <optional>
#include <vector>
#include "../js_atrig.hpp"
#include "../js_trig.hpp"
#include "../jsnum.hpp"
#include "fit.hpp"
#include "kit.hpp"
#include "models.hpp"
#include "parts.hpp"
#include "paris_palaces_common.hpp"

namespace geo {
namespace batch4_hotels {

using palaces::Pal;
using palaces::Storey;

inline constexpr double kPi = 3.141592653589793;

// hotels.ts:15
inline const double ash = surfaceTag("ashlar");

// batch2/tag.ts:5 kit block with a surface tag
inline void block(MeshBuilder& out, double x0, double x1, double z0, double z1, double y0, double y1, const Rgb& colour, double tag) {
  box(out, (x0 + x1) / 2, (y0 + y1) / 2, (z0 + z1) / 2, (x1 - x0) / 2, (y1 - y0) / 2, (z1 - z0) / 2, colour, tag);
}

// hotels.ts:18 World metres to a model's own frame
struct Frame {
  double ox, oz, b, c;
  P2 operator()(double wx, double wz) const {
    const double dx = wx - ox, dz = wz - oz;
    return {dx * jsSin(b) + dz * jsCos(b), dx * jsSin(c) + dz * jsCos(c)};
  }
};
inline Frame frameOf(double ox, double oz, double front) {
  const double b = ((front - 90) * kPi) / 180, c = ((front + 180) * kPi) / 180;
  return {ox, oz, b, c};
}
// hotels.ts:22
inline Ring localRing(const Ring& world, const Frame& f) {
  Ring r;
  for (const P2& p : world) r.push_back(f(p.x, p.z));
  return r;
}

// hotels.ts:27 An elevation drawn once in its own frame and set on the line a-b, facing the side of `to`.
inline void elevation(MeshBuilder& out, const P2& a, const P2& b, const P2& to, const std::function<void(MeshBuilder&, double)>& draw) {
  MeshBuilder q;
  const double L = jsHypot({b.x - a.x, b.z - a.z}), mx = (a.x + b.x) / 2, mz = (a.z + b.z) / 2;
  double nx = (b.z - a.z) / L, nz = -(b.x - a.x) / L;
  if (nx * (to.x - mx) + nz * (to.z - mz) < 0) { nx = -nx; nz = -nz; }
  draw(q, L);
  placed(out, q, jsAtan2(-nx, -nz), mx, mz);
}

enum class Door { none, arch, rect };
// hotels.ts:36 options of classical()
struct ClassicalOpts {
  double e = 0, nob = 0;
  int n = 0;
  std::optional<double> mid;
  bool ped = false;
  Door door = Door::none;
  std::optional<bool> rust, arched, bal;
  bool statues = false;
  std::optional<double> attic, plate;
};

// hotels.ts:36 A hotel's classical front on its plane.
inline void classical(MeshBuilder& q, double L, const Pal& p, const ClassicalOpts& o) {
  using namespace palaces;
  const double P = -(o.plate ? *o.plate : 0.15), bay = L / o.n, mid = o.mid ? *o.mid : 0;
  block(q, -L / 2, L / 2, P, 0.3, 0, o.e, p.stone, ash);  // hotels.ts:38
  if (!o.rust || *o.rust) for (double y = 0.55; y < o.nob - 0.3; y += 0.55) rectOn(q, Face::mz, P, -L / 2, L / 2, y - 0.03, y + 0.03, p.deep, 0.03);  // hotels.ts:39
  slabOn(q, Face::mz, P, -L / 2 - 0.1, L / 2 + 0.1, o.nob - 0.2, o.nob + 0.15, 0.25, p.trim);  // hotels.ts:40
  const double zm = P - 0.7;  // hotels.ts:41
  if (mid != 0) block(q, -(mid * bay) / 2, (mid * bay) / 2, zm, P, 0, o.e + 0.25, shade(p.stone, 1.02), ash);  // hotels.ts:42
  const double top = (o.attic && *o.attic != 0) ? o.e - *o.attic : o.e - 0.9;  // hotels.ts:43
  for (int i = 0; i < o.n; i++) {  // hotels.ts:44
    const double t = -L / 2 + (i + 0.5) * bay;
    const bool inMid = mid > 0 && std::abs(t) < (mid * bay) / 2;
    const double Z = inMid ? zm : P, w = std::min(1.9, bay * 0.52);
    const bool isDoor = o.door != Door::none && std::abs(t) < bay * 0.51;  // hotels.ts:47
    if (isDoor && o.door == Door::arch) {  // hotels.ts:48
      archOn(q, Face::mz, Z, t, 0, w + 1.1, o.nob - 0.9, shade(p.dark, 1.2), 0.08);
      rectOn(q, Face::mz, Z, t - w / 2 - 0.65, t + w / 2 + 0.65, o.nob - 0.8, o.nob - 0.3, p.trim, 0.05);
    } else if (isDoor) {  // hotels.ts:49
      rectOn(q, Face::mz, Z, t - w / 2 - 0.3, t + w / 2 + 0.3, 0, o.nob - 0.6, p.trim, 0.04);
      rectOn(q, Face::mz, Z, t - w / 2, t + w / 2, 0, o.nob - 0.85, shade(p.dark, 1.2), 0.08);
    } else if (o.arched && *o.arched) {  // hotels.ts:50
      archOn(q, Face::mz, Z, t, 0.7, w, o.nob - 1.6, p.glass, 0.08);
    } else {  // hotels.ts:51
      rectOn(q, Face::mz, Z, t - w / 2 - 0.15, t + w / 2 + 0.15, 0.8, o.nob - 1, p.trim, 0.04);
      rectOn(q, Face::mz, Z, t - w / 2, t + w / 2, 0.95, o.nob - 1.15, p.glass, 0.08);
    }
    const double y0 = o.nob + 0.6;  // hotels.ts:54
    rectOn(q, Face::mz, Z, t - w / 2 - 0.2, t + w / 2 + 0.2, y0 - 0.2, top - 0.35, p.trim, 0.04);  // hotels.ts:55
    rectOn(q, Face::mz, Z, t - w / 2, t + w / 2, y0, top - 0.55, p.glass, 0.08);  // hotels.ts:56
    slabOn(q, Face::mz, Z, t - w / 2 - 0.3, t + w / 2 + 0.3, top - 0.35, top - 0.15, 0.2, p.trim);  // hotels.ts:57
    block(q, t - w / 2 - 0.1, t + w / 2 + 0.1, Z - 0.22, Z, y0 - 0.25, y0 - 0.08, p.trim, ash);  // hotels.ts:58
    for (int k = 0; k < 4; k++) {  // hotels.ts:59
      const double x = t - w / 2 + ((k + 0.5) * w) / 4;
      block(q, x - 0.03, x + 0.03, Z - 0.12, Z - 0.09, y0 - 0.1, y0 + 0.8, p.dark, 0);
    }
    if (o.attic && *o.attic != 0) rectOn(q, Face::mz, Z, t - w / 2 + 0.2, t + w / 2 - 0.2, top + 0.45, o.e - 0.75, p.glass, 0.08);  // hotels.ts:60
  }
  for (int i = 0; i <= o.n; i++) {  // hotels.ts:64
    const double t = -L / 2 + i * bay;
    const bool inMid = mid > 0 && std::abs(t) <= (mid * bay) / 2 + 0.01;
    const double Z = inMid ? zm : P;
    if (!inMid && i != 0 && i != o.n) continue;
    slabOn(q, Face::mz, Z, t - 0.32, t + 0.32, o.nob + 0.15, top, 0.16, p.trim);  // hotels.ts:68
    slabOn(q, Face::mz, Z, t - 0.44, t + 0.44, top - 0.5, top, 0.24, shade(p.trim, 1.03));  // hotels.ts:69
  }
  if (o.attic && *o.attic != 0) slabOn(q, Face::mz, P, -L / 2, L / 2, top, top + 0.3, 0.3, p.trim);  // hotels.ts:71
  const double wMid = (mid * bay) / 2;  // hotels.ts:72
  slabOn(q, Face::mz, P, -L / 2 - 0.15, L / 2 + 0.15, o.e - 0.7, o.e, 0.45, p.trim);  // hotels.ts:73
  if (mid != 0) slabOn(q, Face::mz, zm, -wMid - 0.2, wMid + 0.2, o.e - 0.7, o.e + 0.25, 0.45, p.trim);  // hotels.ts:74
  if (o.ped && mid != 0) pedimentOn(q, Face::mz, zm, -wMid - 0.25, wMid + 0.25, o.e + 0.25, std::max(1.3, wMid * 0.28), 0.5, p.trim);  // hotels.ts:75
  if (!o.bal || *o.bal) {  // hotels.ts:76
    const double x0 = (o.ped && mid != 0) ? wMid : 0;
    std::vector<std::array<double, 2>> segs;
    if (x0 != 0) segs = {{-L / 2, -x0}, {x0, L / 2}};
    else segs = {{-L / 2, L / 2}};
    for (const auto& ab : segs) {
      SideOpts so;
      so.sides = std::vector<Face>{Face::mz};
      so.h = 0.95;
      balustrade(q, ab[0], ab[1], -0.2, 0.2, o.e, p, so);  // hotels.ts:78
    }
    if (o.statues) for (double t : {-L / 2 + 0.5, -wMid, wMid, L / 2 - 0.5}) statue(q, t, -0.2, o.e, 1.7, p.trim);  // hotels.ts:79
  }
}

// hotels.ts:81 A ring cut by the line z = zc (Sutherland-Hodgman)
inline Ring clipZ(const Ring& r, double zc, bool above) {
  auto inside = [&](const P2& q) { return above ? q.z >= zc : q.z <= zc; };
  Ring o;
  for (size_t i = 0; i < r.size(); i++) {  // hotels.ts:84
    const P2 a = r[i], c = r[(i + 1) % r.size()];
    if (inside(a)) o.push_back(a);
    if (inside(a) != inside(c)) { const double t = (zc - a.z) / (c.z - a.z); o.push_back({a.x + (c.x - a.x) * t, zc}); }
  }
  return o;
}

// hotels.ts:93 options of shell()
struct ShellOpts {
  double eaves = 0;
  std::vector<Storey> storeys;
  double bay = 0;
  std::optional<double> win, rise, inset;
  std::optional<bool> dormers;
  std::optional<Rgb> shutters;
};

// hotels.ts:93 OSM's outline, walled and roofed, with green shutters where it asks.
inline void shell(MeshBuilder& out, const Ring& ring, const Pal& p, const ShellOpts& o) {
  palaces::ExtrudeOpts eo;
  eo.eaves = o.eaves; eo.storeys = o.storeys; eo.bay = o.bay; eo.win = o.win; eo.rise = o.rise; eo.inset = o.inset; eo.dormers = o.dormers;
  eo.frames = true;
  palaces::extrude(out, {ring}, p, eo);  // hotels.ts:94
  if (!o.shutters) return;
  double area = 0;
  for (size_t i = 0; i < ring.size(); i++) { const P2& q = ring[i]; const P2& r = ring[(i + 1) % ring.size()]; area = area + (q.x * r.z - r.x * q.z); }  // hotels.ts:96
  const Ring cw = area > 0 ? ring : Ring(ring.rbegin(), ring.rend());
  const double win = o.win ? *o.win : 1.5;
  for (size_t i = 0; i < cw.size(); i++) {  // hotels.ts:99
    const EdgeAt e = edgeAt(cw, (int)i);
    if (e.L < 3) continue;
    const double nb = std::max(1.0, jsRound((e.L - 1.2) / o.bay)), step = (e.L - 1.2) / nb;
    for (int j = 0; j < nb; j++) {
      const double u = 0.6 + step * (j + 0.5);
      for (const Storey& s : o.storeys) {
        const double y0 = s.y + (s.sill ? *s.sill : 0.9);
        for (double k : {-1.0, 1.0}) {
          const double c = u + k * (win / 2 + 0.33);
          auto P = [&](double uu, double y) -> V3 { return {e.a.x + e.tx * uu + e.nx * 0.14, y, e.a.z + e.tz * uu + e.nz * 0.14}; };
          out.quad({{P(c - 0.3, y0), P(c + 0.3, y0), P(c + 0.3, y0 + s.h), P(c - 0.3, y0 + s.h)}}, {e.nx, 0, e.nz}, UVQ, *o.shutters, 0);  // hotels.ts:112
        }
      }
    }
  }
}

// hotels.ts rings.ts: OSM outlines, world metres
inline Ring CERNUSCHI() { return palaces::pts({-1413.8, 2114.6, -1422.3, 2134.9, -1424.2, 2134.1, -1424.3, 2134.3, -1430.3, 2131.7, -1430.4, 2131.9, -1430.9, 2131.7, -1430.8, 2131.5, -1432.0, 2131, -1434.1, 2130.1, -1434.2, 2130.3, -1434.6, 2130.1, -1434.5, 2129.9, -1440.5, 2127.4, -1430.2, 2102.6, -1426.9, 2097.8, -1426.5, 2098.0, -1425.5, 2095.5, -1425.0, 2095.8, -1423.0, 2090.8, -1418.0, 2092.8, -1420.0, 2097.7, -1416.9, 2099.0, -1412.4, 2088.3, -1411.5, 2088.8, -1404.7, 2092.6, -1407.8, 2100.2}); }
inline Ring CAMONDO() { return palaces::pts({-1394.5, 2046.9, -1403.4, 2059.2, -1413.5, 2073.6, -1414.6, 2072.9, -1418.9, 2078.8, -1419.5, 2078.5, -1432.9, 2097.1, -1442.0, 2090.7, -1436.2, 2082.7, -1436.5, 2082.4, -1436.7, 2082.2, -1436.9, 2082.0, -1437.2, 2081.7, -1437.5, 2081.3, -1437.7, 2081.0, -1438.0, 2080.5, -1438.2, 2080.0, -1438.4, 2079.6, -1438.5, 2079.1, -1438.7, 2078.6, -1438.8, 2078.2, -1438.8, 2077.8, -1438.8, 2077.2, -1438.8, 2076.6, -1438.7, 2076.0, -1438.6, 2075.5, -1438.5, 2075.1, -1438.3, 2074.7, -1438.2, 2074.3, -1437.9, 2073.9, -1437.7, 2073.6, -1437.5, 2073.2, -1445.4, 2067.6, -1438.7, 2058.2, -1438.2, 2058.6, -1434.5, 2053.5, -1431.4, 2055.8, -1430.7, 2056.3, -1430.8, 2056.6, -1430.9, 2056.9, -1431.0, 2057.1, -1431.0, 2057.3, -1431.0, 2058.1, -1430.9, 2058.5, -1430.8, 2058.8, -1430.7, 2059.2, -1430.5, 2059.5, -1430.3, 2059.8, -1430.0, 2060.0, -1429.7, 2060.3, -1427.8, 2061.7, -1427.6, 2061.6, -1427.2, 2061.9, -1427.2, 2062.1, -1422.5, 2065.4, -1422.4, 2065.4, -1421.9, 2065.7, -1421.9, 2065.9, -1419.6, 2067.4, -1419.3, 2067.5, -1419, 2067.7, -1418.7, 2067.7, -1418.5, 2067.8, -1418.2, 2067.8, -1417.8, 2067.8, -1417.3, 2067.7, -1417.0, 2067.7, -1416.7, 2067.5, -1416.4, 2067.4, -1416.2, 2067.2, -1415.9, 2066.9, -1415.2, 2067.4, -1408.8, 2058.4, -1410.2, 2057.4, -1409.9, 2057.1, -1409.6, 2056.5, -1409.4, 2056.0, -1409.2, 2055.1, -1409.1, 2054.5, -1409.0, 2053.5, -1408.9, 2052.9, -1409.0, 2052.2, -1409.1, 2051.6, -1409.2, 2050.9, -1409.4, 2050.3, -1409.8, 2049.5, -1410.0, 2049.1, -1410.3, 2048.5, -1411.0, 2047.9, -1410.7, 2047.5, -1413.9, 2045.2, -1414.2, 2045.6, -1415.1, 2045.0, -1415.7, 2044.9, -1416.4, 2044.9, -1417.2, 2044.8, -1417.9, 2044.8, -1418.7, 2044.9, -1419.4, 2045.1, -1420.1, 2045.2, -1420.7, 2045.5, -1421.3, 2045.8, -1421.9, 2046.2, -1422.4, 2046.6, -1422.8, 2046.9, -1423.3, 2047.4, -1423.7, 2047.8, -1424.9, 2046.8, -1423.5, 2044.9, -1432.4, 2038.4, -1423.5, 2025.8, -1414.0, 2032.8, -1406.2, 2038.4, -1400.2, 2042.8}); }
inline Ring BIRON() { return palaces::pts({-1204.2, -584.8, -1203.6, -584.9, -1203.6, -585.4, -1203.4, -585.9, -1203.0, -586.2, -1202.5, -586.5, -1202.7, -587.1, -1201.5, -587.3, -1199.2, -587.7, -1197.8, -588, -1197.6, -587.2, -1196.8, -586.9, -1196.5, -586.7, -1196.2, -586.2, -1195.5, -586.3, -1195.4, -585.6, -1189.0, -586.6, -1189.0, -587.2, -1188.5, -587.3, -1178.9, -588.9, -1178.7, -588.2, -1172.5, -589.2, -1172.6, -590.0, -1171.9, -590.2, -1171.9, -590.8, -1171.7, -591.2, -1171.3, -591.6, -1170.9, -591.8, -1170.9, -592.4, -1169.6, -592.6, -1167.4, -593.0, -1166.1, -593.2, -1165.9, -592.3, -1165.3, -592.1, -1165.0, -591.9, -1164.6, -591.3, -1163.9, -591.4, -1163.5, -589.2, -1163.2, -587.0, -1163.2, -586.9, -1162.9, -585.7, -1162.6, -585.7, -1162.3, -584.2, -1161.3, -578.3, -1161, -576.4, -1161.4, -576.3, -1160.3, -570.4, -1165.3, -569.5, -1169.1, -568.8, -1169.2, -569.4, -1175.5, -568.3, -1175.4, -567.8, -1179.2, -567.1, -1180.6, -566.9, -1185.8, -566.0, -1186.0, -566.5, -1187.4, -566.3, -1191.8, -565.5, -1191.7, -565.0, -1200.6, -563.6, -1201.6, -569.6, -1201.8, -569.6, -1202.1, -571.1, -1202.5, -573.4, -1202.6, -573.9, -1203.0, -576.2, -1203.5, -579.0, -1203.2, -579.1, -1203.4, -580.1, -1203.8, -582.5}); }
inline Ring BALZAC() { return palaces::pts({-3724.0, -574.8, -3726.5, -578.0, -3729.0, -576.7, -3729.2, -576.6, -3730.2, -578.0, -3736.3, -573.8, -3736.6, -573.6, -3740.3, -579.1, -3741.1, -578.5, -3741.8, -578.6, -3742.4, -579.6, -3742.3, -580.0, -3741.4, -580.6, -3745.6, -586.6, -3734.5, -598.0, -3730.3, -594.3, -3737.1, -587.3, -3731.1, -578.9, -3721.4, -587.1, -3715.1, -580.0, -3714.9, -579.8}); }
inline Ring ROMANTIQUE() { return palaces::pts({106.8, 2338.7, 103.3, 2339.9, 98.3, 2324.4, 97.3, 2324.6, 94.4, 2316.7, 94.7, 2316.6, 93.2, 2312.4, 92.2, 2309.4, 104.0, 2305.5, 104.2, 2305.4, 107.1, 2313.6, 99.5, 2316.1}); }
inline Ring MOREAU() { return palaces::pts({189.7, 1943.4, 185.0, 1944.2, 184.7, 1942.1, 179.2, 1942.9, 179.2, 1943.2, 178.3, 1943.3, 178.3, 1942.9, 176.8, 1943.2, 175.7, 1936.7, 176.0, 1936.3, 176.3, 1936.1, 176.6, 1936.1, 176.4, 1934.9, 176.2, 1933.8, 175.9, 1933.8, 175.7, 1933.8, 175.1, 1933.5, 174.9, 1932.4, 186.2, 1930.6, 190.2, 1930.0, 195.6, 1929.2, 196.9, 1939.9, 190.2, 1941.2, 190.4, 1943.3}); }
inline Ring BOURDELLE() { return palaces::pts({-991.8, -1926.0, -984.5, -1952.5, -982.2, -1951.9, -980.4, -1951.4, -985.0, -1933.6, -966.6, -1928.9, -962.0, -1946.5, -958.6, -1945.6, -955.8, -1944.9, -962.5, -1919.0, -963.2, -1916.4, -967.6, -1899.0, -972.9, -1900.5, -973.5, -1897.4, -979.1, -1898.5, -998.4, -1902.1, -995.5, -1912.6, -993.7, -1919.6}); }
inline Ring ZADKINE() { return palaces::pts({128.0, -1983.4, 124.8, -1979.6, 123.4, -1980.8, 122.7, -1980.0, 117.7, -1984.2, 118.4, -1985.0, 117.0, -1986.2, 120.2, -1990.0, 121.9, -1988.6, 126.2, -1984.9}); }
inline Ring LAROCHE() { return palaces::pts({-4888.4, -958.0, -4885.8, -961.4, -4887.2, -962.5, -4887.7, -962.5, -4888.8, -963.1, -4889.3, -964.0, -4881.8, -973.9, -4881.5, -974.3, -4867.8, -964.0, -4870.6, -960.3, -4873.2, -961.1, -4875.2, -962.4, -4876.7, -963.8, -4877.3, -964.5, -4877.9, -965.8, -4879.3, -966.8, -4882.4, -962.7, -4880.9, -961.5, -4885.2, -955.6}); }
inline Ring JEANNERET() { return palaces::pts({-4888.4, -958.0, -4885.2, -955.6, -4890.1, -949.2, -4889.4, -948.6, -4892.0, -945.2, -4899.0, -951.3, -4894.6, -957.1, -4891.9, -960.7}); }

// hotels.ts:122 Le Musee Cernuschi
inline void museeCernuschi(MeshBuilder& out, const Fit&) {
  using namespace palaces;
  const Frame f = frameOf(-1422.6, 2111.6, 337.6);
  const Pal p = palette("#c8bea8", "#4e555b");
  const Ring ring = localRing(CERNUSCHI(), f);
  ShellOpts so;
  so.eaves = 15; so.storeys = {{0.6, 3.2}, {5.4, 4.6}}; so.bay = 3.8; so.win = 1.7; so.rise = 4; so.inset = 2.4; so.dormers = true;
  shell(out, ring, p, so);  // hotels.ts:125
  const P2 a = f(-1422.3, 2134.9), b = f(-1440.5, 2127.4);  // hotels.ts:126
  elevation(out, a, b, f(-1450, 2160), [&](MeshBuilder& q, double L) {  // hotels.ts:127
    ClassicalOpts co;
    co.e = 15; co.nob = 5.6; co.n = 3; co.mid = 1; co.door = Door::arch; co.attic = 2.4; co.bal = true; co.plate = 0.5;
    classical(q, L, p, co);  // hotels.ts:128
    for (double t : {-L / 6, L / 6}) {  // hotels.ts:130
      rectOn(q, Face::mz, -0.5, t - 0.7, t + 0.7, 9.6, 11, p.deep, 0.06);
      segmentOn(q, Face::mz, -0.5, t, 10, 1, 0.55, shade(p.trim, 1.04), 0.1);
    }
    block(q, -L / 2, L / 2, -0.2, 0.3, 15, 15.1, p.trim, ash);  // hotels.ts:134
  });
}

// hotels.ts:141 Le Musee Nissim-de-Camondo
inline void museeCamondo(MeshBuilder& out, const Fit&) {
  using namespace palaces;
  const Frame f = frameOf(-1420, 2061.5, 142.6);
  const Pal p = palette("#c9c0aa", "#585f64");
  const Ring ring = localRing(CAMONDO(), f);
  const double zc = 3;  // hotels.ts:145
  size_t corner = 0;
  {
    size_t best = 0;
    for (size_t i = 0; i < ring.size(); i++)
      if (jsHypot({ring[i].x - 7.4, ring[i].z - 1.8}) < jsHypot({ring[best].x - 7.4, ring[best].z - 1.8})) best = i;
    corner = best;
  }
  ShellOpts s1;
  s1.eaves = 15.5; s1.storeys = {{0.3, 3.4}, {5.2, 5.2}}; s1.bay = 3.4; s1.win = 1.8; s1.rise = 1.2; s1.inset = 2.6; s1.dormers = false;
  shell(out, clipZ(ring, zc, true), p, s1);  // hotels.ts:146
  Ring wing = {ring[0], ring[1], {12.1, zc}, {7.45, zc}};  // hotels.ts:147
  for (size_t i = corner; i < ring.size(); i++) wing.push_back(ring[i]);
  ShellOpts s2;
  s2.eaves = 6.75; s2.storeys = {{0.3, 3.4}}; s2.bay = 3.4; s2.win = 1.8; s2.rise = 1.4; s2.inset = 1.6; s2.dormers = false;
  shell(out, wing, p, s2);
  const P2 FAR = f(-1520, 2100);  // hotels.ts:148
  auto garden = [&](MeshBuilder& q, double L) {
    ClassicalOpts co;
    co.e = 15.5; co.nob = 5; co.n = 3; co.rust = true;
    classical(q, L, p, co);
  };
  elevation(out, f(-1432.9, 2097.1), f(-1442, 2090.7), FAR, garden);  // hotels.ts:150
  elevation(out, f(-1445.4, 2067.6), f(-1438.7, 2058.2), FAR, garden);  // hotels.ts:151
  elevation(out, f(-1436.2, 2082.7), f(-1442, 2090.7), FAR, garden);  // hotels.ts:152
  const P2 c = f(-1437.9, 2077.6);  // hotels.ts:154
  const double R = 5.4;
  prism(out, c.x, c.z, 0, 15.2, R, 18, p.stone, ash);  // hotels.ts:155
  prism(out, c.x, c.z, 4.9, 5.25, R + 0.2, 18, p.trim, 0);  // hotels.ts:156
  prism(out, c.x, c.z, 14.5, 15.5, R + 0.4, 18, p.trim, 0);  // hotels.ts:157
  for (int i = 0; i < 12; i++) {  // hotels.ts:158
    const double a = (i / 12.0) * kPi * 2, x = c.x + jsCos(a) * (R + 0.08), z = c.z + jsSin(a) * (R + 0.08);
    block(out, x - 0.2, x + 0.2, z - 0.2, z + 0.2, 5.25, 14.5, shade(p.trim, 1.02), ash);
    const double m = a + kPi / 12, xm = c.x + jsCos(m) * (R + 0.04), zm = c.z + jsSin(m) * (R + 0.04);  // hotels.ts:161
    block(out, xm - 0.55, xm + 0.55, zm - 0.55, zm + 0.55, 6, 13.6, p.glass, 0);
    block(out, xm - 0.55, xm + 0.55, zm - 0.55, zm + 0.55, 1, 4, p.glass, 0);
  }
  prism(out, c.x, c.z, 15.5, 15.9, R - 0.2, 18, p.slate, surfaceTag("metal"), R - 1.4);  // hotels.ts:165
  elevation(out, f(-1413.5, 2073.6), f(-1431.4, 2055.8), f(-1400, 2040), [&](MeshBuilder& q, double L) {  // hotels.ts:167
    ClassicalOpts co;
    co.e = 15.5; co.nob = 5; co.n = 5; co.mid = 3; co.door = Door::rect; co.ped = true;
    classical(q, L, p, co);
  });
  const P2 gA = f(-1394.5, 2046.9), gB = f(-1420, 2028);  // hotels.ts:168
  elevation(out, gA, gB, f(-1390, 2020), [&](MeshBuilder& q, double L) {  // hotels.ts:169
    block(q, -L / 2, L / 2, -0.15, 3, 0, 6.2, p.stone, ash);
    block(q, -L / 2 - 0.2, L / 2 + 0.2, -0.3, 3.1, 6.2, 6.75, p.trim, ash);
    for (double y = 0.5; y < 5.5; y += 0.5) rectOn(q, Face::mz, -0.15, -L / 2, L / 2, y - 0.03, y + 0.03, p.deep, 0.03);  // hotels.ts:172
    for (double t : {-8.0, 8.0}) {  // hotels.ts:173
      archOn(q, Face::mz, -0.15, t, 0.6, 2.3, 4.2, p.glass, 0.08);
      archOn(q, Face::mz, -0.15, t - 3.4, 0.6, 2, 3.8, p.glass, 0.08);
      archOn(q, Face::mz, -0.15, t + 3.4, 0.6, 2, 3.8, p.glass, 0.08);
    }
    archOn(q, Face::mz, -0.15, 0, 0, 4.2, 5.2, hex("#2f3534"), 0.08);  // hotels.ts:174
    rectOn(q, Face::mz, -0.15, -1.7, 1.7, 5.3, 5.95, p.trim, 0.1);  // hotels.ts:175
    SideOpts so;
    so.sides = std::vector<Face>{Face::mz};
    so.h = 0.8;
    balustrade(q, -L / 2, L / 2, -0.15, 0.4, 6.75, p, so);  // hotels.ts:176
  });
}

// hotels.ts:183 L'Hotel Biron, Le Musee Rodin
inline void hotelBiron(MeshBuilder& out, const Fit&) {
  using namespace palaces;
  const Frame f = frameOf(-1182.3, -578.4, 189.4);
  const Pal p = palette("#c6bca4", "#4f565b");
  const Ring ring = localRing(BIRON(), f);
  ShellOpts so;
  so.eaves = 13.2; so.storeys = {{0.5, 4}, {6.6, 4}}; so.bay = 3.6; so.win = 1.8; so.rise = 5; so.inset = 3; so.dormers = true;
  shell(out, ring, p, so);  // hotels.ts:186
  elevation(out, f(-1204.2, -584.8), f(-1163.5, -589.2), f(-1180, -640), [&](MeshBuilder& q, double L) {  // hotels.ts:188
    ClassicalOpts co;
    co.e = 13.2; co.nob = 6; co.n = 11; co.mid = 3; co.ped = true; co.arched = true; co.rust = false; co.door = Door::none; co.bal = false; co.plate = 1.6;
    classical(q, L, p, co);
  });
  elevation(out, f(-1200.6, -563.5), f(-1160.3, -570.4), f(-1180, -520), [&](MeshBuilder& q, double L) {  // hotels.ts:189
    ClassicalOpts co;
    co.e = 13.2; co.nob = 6; co.n = 11; co.mid = 3; co.ped = true; co.arched = true; co.rust = false; co.door = Door::arch; co.bal = false; co.plate = 1.6;
    classical(q, L, p, co);
  });
}

// hotels.ts:196 La Maison de Balzac
inline void maisonBalzac(MeshBuilder& out, const Fit&) {
  const Frame f = frameOf(-3730.3, -585.8, 180);
  const Pal p = palaces::palette("#c2b392", "#7c5b45");
  ShellOpts so;
  so.eaves = 6.4; so.storeys = {{0.2, 2}, {3.4, 1.9}}; so.bay = 3.1; so.win = 1; so.rise = 2.4; so.inset = 2.2; so.dormers = false; so.shutters = hex("#3c5a45");
  shell(out, localRing(BALZAC(), f), p, so);  // hotels.ts:198
}

// hotels.ts:204 Le Musee de la Vie romantique
inline void vieRomantique(MeshBuilder& out, const Fit&) {
  const Frame f = frameOf(99.7, 2322.7, 180);
  const Pal p = palaces::palette("#b89a68", "#8a6147");
  ShellOpts so;
  so.eaves = 7; so.storeys = {{0.2, 2.2}, {3.8, 2}}; so.bay = 3.2; so.win = 1.05; so.rise = 1.8; so.inset = 1.6; so.dormers = false; so.shutters = hex("#3f6348");
  shell(out, localRing(ROMANTIQUE(), f), p, so);  // hotels.ts:207
}

// hotels.ts:212 Le Musee Gustave-Moreau
inline void museeMoreau(MeshBuilder& out, const Fit&) {
  const Frame f = frameOf(185.9, 1936.7, 180);
  const Pal p = palaces::palette("#c1b8a4", "#50575c");
  ShellOpts so;
  Storey s3{7.9, 3.4}; s3.sill = 0.2;
  Storey s4{12.4, 4}; s4.sill = 0.2;
  so.eaves = 17.5; so.storeys = {{0.3, 2.6}, {4.2, 2.4}, s3, s4}; so.bay = 3.6; so.win = 2.8; so.rise = 1.8; so.inset = 1.2; so.dormers = false;
  shell(out, localRing(MOREAU(), f), p, so);  // hotels.ts:215
}

// hotels.ts:220 Le Musee Bourdelle
inline void museeBourdelle(MeshBuilder& out, const Fit&) {
  const Frame f = frameOf(-977.1, -1924.9, 180);
  Pal p = palaces::palette("#6f4a3d", "#5b6065");
  p.trim = hex("#a49a87");  // hotels.ts:223
  ShellOpts so;
  Storey s1{0.2, 5.6}; s1.sill = 0.3;
  so.eaves = 8.4; so.storeys = {s1}; so.bay = 4.4; so.win = 3.1; so.rise = 1; so.inset = 2.2; so.dormers = false;
  shell(out, localRing(BOURDELLE(), f), p, so);  // hotels.ts:224
}

// hotels.ts:227 Le Musee Zadkine
inline void museeZadkine(MeshBuilder& out, const Fit&) {
  const Frame f = frameOf(122.5, -1984.8, 180);
  const Pal p = palaces::palette("#bab5a6", "#80604b");
  ShellOpts so;
  so.eaves = 5.6; so.storeys = {{0.2, 1.9}, {3.2, 1.6}}; so.bay = 2.8; so.win = 1; so.rise = 1.6; so.inset = 1.5; so.dormers = false; so.shutters = hex("#5a6e77");
  shell(out, localRing(ZADKINE(), f), p, so);  // hotels.ts:230
}

// hotels.ts:262 a fan about the centre
inline void extrudeCap(MeshBuilder& out, const Ring& r, double y, const Rgb& c) {
  double mx = 0, mz = 0;
  for (const P2& q : r) { mx += q.x; mz += q.z; }
  mx /= r.size(); mz /= r.size();
  for (size_t i = 0; i < r.size(); i++) {
    const P2 a = r[i], b = r[(i + 1) % r.size()];
    out.quad({{{mx, y, mz}, {b.x, y, b.z}, {a.x, y, a.z}, {mx, y, mz}}}, {0, 1, 0}, UVQ, c, 0);
  }
}

// hotels.ts:236 Les Maisons La Roche et Jeanneret
inline void maisonLaRoche(MeshBuilder& out, const Fit&) {
  const Frame f = frameOf(-4878.6, -964.9, 180);
  const Rgb W = hex("#c5c1b5"), GLASS = {0.11, 0.13, 0.15}, DARK = hex("#2a2b2b");
  auto wall = [&](const Ring& flatRing, double h, const std::vector<double>& gaps) {  // hotels.ts:238
    const Ring ring = localRing(flatRing, f);
    double area = 0;
    for (size_t i = 0; i < ring.size(); i++) { const P2& q = ring[i]; const P2& r = ring[(i + 1) % ring.size()]; area = area + (q.x * r.z - r.x * q.z); }
    const Ring r = area > 0 ? ring : Ring(ring.rbegin(), ring.rend());
    for (size_t i = 0; i < r.size(); i++) {  // hotels.ts:240
      const EdgeAt e = edgeAt(r, (int)i);
      auto P = [&](double u, double y, double d = 0) -> V3 { return {e.a.x + e.tx * u + e.nx * d, y, e.a.z + e.tz * u + e.nz * d}; };
      const V3 n{e.nx, 0, e.nz};
      out.quad({{P(0, 0), P(e.L, 0), P(e.L, h), P(0, h)}}, n, UVQ, W, 0);  // hotels.ts:243
      if (e.L > 2.6) for (double g : gaps) {  // hotels.ts:244
        out.quad({{P(0.5, g, 0.05), P(e.L - 0.5, g, 0.05), P(e.L - 0.5, g + 1.25, 0.05), P(0.5, g + 1.25, 0.05)}}, n, UVQ, GLASS, 0);
        for (double u = 0.5; u <= e.L - 0.5; u += 1.05)
          out.quad({{P(u - 0.025, g, 0.07), P(u + 0.025, g, 0.07), P(u + 0.025, g + 1.25, 0.07), P(u - 0.025, g + 1.25, 0.07)}}, n, UVQ, DARK, 0);
      }
    }
    auto cap = [&](double y, const Rgb& c) {  // hotels.ts:250
      MeshBuilder m;
      extrudeCap(m, r, y, c);
      for (size_t k = 0; k < m.positions.size(); k++) out.positions.push_back(m.positions[k]);
      for (double v : m.normals) out.normals.push_back(v);
      for (double v : m.uvs) out.uvs.push_back(v);
      for (double v : m.colors) out.colors.push_back(v);
      const uint32_t base = (uint32_t)((out.positions.size() - m.positions.size()) / 3);
      for (uint32_t v : m.indices) out.indices.push_back(base + v);
    };
    cap(h, shade(W, 0.92));  // hotels.ts:251
  };
  wall(LAROCHE(), 9.6, {1.6, 5.2, 7.6});  // hotels.ts:253
  wall(JEANNERET(), 11, {1.6, 4.6, 7.8});  // hotels.ts:254
  const P2 c = f(-4874.4, -961.6);  // hotels.ts:256
  prism(out, c.x, c.z, 0, 3.4, 0.28, 10, shade(W, 0.97), 0);  // hotels.ts:257
  const P2 r0 = f(-4876, -968);  // hotels.ts:259
  block(out, r0.x - 1, r0.x + 1, r0.z - 0.5, r0.z + 0.5, 9.6, 10.6, W, 0);  // hotels.ts:260
}

}  // namespace batch4_hotels
}  // namespace geo
