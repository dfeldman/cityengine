// paris/defense2/laPacific.ts — La Pacifique tower, whole file. Line-by-line; `// laPacific.ts:N` tags.
#pragma once
#include <algorithm>
#include <cmath>
#include <utility>
#include "kit.hpp"
#include "models.hpp"
#include "tower.hpp"

namespace geo {

namespace la_pacific_ts {  // laPacific.ts's file-local tunables
// laPacific.ts:12
constexpr double HEIGHT = 90.6, LOBBY_H = 6;
// laPacific.ts:13
inline const char* WALL = "#c4ccd2";
inline const char* GLASS = "#86a0b4";
inline const char* ROOF = "#8a8c8a";
inline const char* LOBBY = "#3c454b";
inline const char* PARAPET = "#cfd1d0";
// laPacific.ts:14
constexpr double FLOOR = 3.6, PITCH = 1.6;
// laPacific.ts:16
constexpr double GATE_W = 0.22, GATE_H = 0.42, GATE_DEPTH = 0.6;
inline const char* GATE_COL = "#2f363b";
// laPacific.ts:18
constexpr double BRIDGE_Y = 7, BRIDGE_SPAN = 0.35, BRIDGE_REACH = 6, BRIDGE_W = 3.5;
inline const char* BRIDGE_COL = "#6e7478";
// laPacific.ts:20
constexpr double PAV_W = 0.25, PAV_D = 0.7, PAV_H = 4, PAV_ROOF_H = 3;
inline const char* PAV_COL = "#c6c9c8";
inline const char* PAV_ROOF = "#5b6266";
}  // namespace la_pacific_ts

// laPacific.ts:22 — laPacific: a curtain-wall crescent tower with a gate and bridge on its curved face and a hipped pavilion
inline void laPacific(MeshBuilder& out, const Fit& fit) {
  tower(out, fit, [] {  // laPacific.ts:23-28
    TowerSpec spec;
    spec.height = la_pacific_ts::HEIGHT;
    spec.roof = hex(la_pacific_ts::ROOF);
    BaseSpec base;
    base.height = la_pacific_ts::LOBBY_H;
    base.face.kind = FaceKind::curtain;
    base.face.wall = hex(la_pacific_ts::WALL);
    base.face.glass = hex(la_pacific_ts::LOBBY);
    base.face.floor = la_pacific_ts::LOBBY_H;
    base.face.pitch = 3;
    base.face.material = "glass";
    spec.base = base;
    Tier t;  // laPacific.ts:24
    t.to = 1;
    t.face.kind = FaceKind::curtain;
    t.face.wall = hex(la_pacific_ts::WALL);
    t.face.glass = hex(la_pacific_ts::GLASS);
    t.face.floor = la_pacific_ts::FLOOR;
    t.face.pitch = la_pacific_ts::PITCH;
    t.face.material = "glass";
    spec.tiers = {t};
    Crown crown;  // laPacific.ts:25
    crown.kind = "parapet";
    crown.height = 1.5;
    crown.colour = hex(la_pacific_ts::PARAPET);
    crown.material = "metal";
    spec.crown = crown;
    return spec;
  }());
  const double hx = fit.hx, hz = fit.hz;  // laPacific.ts:29
  // laPacific.ts:30-31 the curved (bulging) long face: of the ring's two crossings of x = 0, the one farther from the axis
  const Ring ring = fit.ring ? *fit.ring : Ring{};  // laPacific.ts:32 fit.ring ?? []
  double zf = -hz;  // laPacific.ts:33
  for (size_t i = 0; i < ring.size(); i++) {  // laPacific.ts:34
    const P2 a = ring[i], b = ring[(i + 1) % ring.size()];
    if ((a.x <= 0) != (b.x <= 0)) {
      const double t = a.x / (a.x - b.x);
      const double z = a.z + (b.z - a.z) * t;
      if (std::fabs(z) > std::fabs(zf) || zf == -hz) zf = z;
    }
  }
  const double s = zf < 0 ? -1 : 1;  // laPacific.ts:38
  double zo = 0;  // laPacific.ts:39
  for (size_t i = 0; i < ring.size(); i++) {  // laPacific.ts:40
    const P2 a = ring[i], b = ring[(i + 1) % ring.size()];
    if ((a.x <= 0) != (b.x <= 0)) {
      const double t = a.x / (a.x - b.x);
      const double z = a.z + (b.z - a.z) * t;
      if (std::fabs(z - zf) > 0.5) zo = z;
    }
  }
  const double zc = (zf + zo) / 2, half = std::fabs(zf - zo) / 2;  // laPacific.ts:44
  const double gw = la_pacific_ts::GATE_W * hx;  // laPacific.ts:45
  // laPacific.ts:46 const zr = (d) => { const p = zf + s * d; return p < zf ? [p, zf - s*0.05] : [zf - s*0.05, p] }
  auto zr = [&](double d) -> std::pair<double, double> {
    const double p = zf + s * d;
    return p < zf ? std::pair<double, double>{p, zf - s * 0.05} : std::pair<double, double>{zf - s * 0.05, p};
  };
  const auto [g0, g1] = zr(-la_pacific_ts::GATE_DEPTH);  // laPacific.ts:47
  block(out, -gw, gw, std::min(g0, g1), std::max(g0, g1), la_pacific_ts::LOBBY_H,
        la_pacific_ts::LOBBY_H + la_pacific_ts::GATE_H * la_pacific_ts::HEIGHT, hex(la_pacific_ts::GATE_COL));  // laPacific.ts:48
  const double bs = la_pacific_ts::BRIDGE_SPAN * hx;  // laPacific.ts:49
  const double d0 = zf + s * la_pacific_ts::BRIDGE_REACH, d1 = zf + s * (la_pacific_ts::BRIDGE_REACH + la_pacific_ts::BRIDGE_W);  // laPacific.ts:50
  block(out, -bs, bs, std::min(d0, d1), std::max(d0, d1), la_pacific_ts::BRIDGE_Y - 0.6, la_pacific_ts::BRIDGE_Y,
        hex(la_pacific_ts::BRIDGE_COL));  // laPacific.ts:51
  for (double e : {-1.0, 1.0}) {  // laPacific.ts:52 the two bridge rails
    block(out, e * bs - 0.4, e * bs + 0.4, std::min(zf, d1), std::max(zf, d1), la_pacific_ts::BRIDGE_Y - 0.6,
          la_pacific_ts::BRIDGE_Y, hex(la_pacific_ts::BRIDGE_COL));
  }
  const double px = la_pacific_ts::PAV_W * hx, pz = la_pacific_ts::PAV_D * half;  // laPacific.ts:53
  block(out, -px, px, zc - pz, zc + pz, la_pacific_ts::HEIGHT, la_pacific_ts::HEIGHT + la_pacific_ts::PAV_H,
        hex(la_pacific_ts::PAV_COL));  // laPacific.ts:54
  roof(out, -px - 1, px + 1, zc - pz - 1, zc + pz + 1, la_pacific_ts::HEIGHT + la_pacific_ts::PAV_H,
          la_pacific_ts::PAV_ROOF_H, px * 0.7, pz * 0.4, hex(la_pacific_ts::PAV_ROOF));  // laPacific.ts:55
}

}  // namespace geo
