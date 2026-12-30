// overhead.hpp — src/render/overhead.ts OverheadLines.addRails: the contact wire 5.8 m over electric tram track and the bracket poles that carry it.
// Line-by-line port, TS names kept. The Babylon tail (new Mesh, cartoonMaterial 'cartoonOverhead' static, renderingGroupId 3) and the `done` set (a rail built once per tile) are the caller's:
// overheadRails() returns one MeshBuilder per rail that drew anything, in the rail order (the TS makes one mesh per rail: `overhead:<id>|<tile>`).
// `ground` = terrain.heightAt; `blocked` = OverheadLines.blocked (a pole may not stand at x, z), or empty.
#pragma once
#include "tune.hpp"
#include <functional>
#include <string>
#include <utility>
#include <vector>
#include "jsnum.hpp"
#include "landmarks/models.hpp"
#include "js_trig.hpp"
#include "package.hpp"
#include "projection.hpp"
#include "tile.hpp"
#include "wires.hpp"

namespace geo {
namespace overhead {

inline const Rgb WIRE{0.1, 0.1, 0.11};   // overhead.ts:20
inline const Rgb POLE{0.3, 0.34, 0.32};  // :21
TUNE(double, WIRE_Y, 5.8);           // :22
TUNE(double, SPAN, 38);              // :23

struct RailMesh { double id = 0; MeshBuilder mesh, wire; };   // wire: (port) the contact wire as strips, wires.hpp

/** :36 addRails(rails, tileKey): the stretch of each electric tram track INSIDE the tile (tx, tz), or the whole line when `inTile` is false */
inline std::vector<RailMesh> overheadRails(const std::vector<PackedRail>& rails, bool hasTile, double tx, double tz, double TILE,
                                            const std::function<double(double, double)>& ground, const std::function<bool(double, double)>& blocked) {
  std::vector<RailMesh> res;
  const double rx0 = tx * TILE, rz0 = tz * TILE, rx1 = (tx + 1) * TILE, rz1 = (tz + 1) * TILE;
  auto inRect = [&](double x, double z) -> bool { return !hasTile || (x >= rx0 && x < rx1 && z >= rz0 && z < rz1); };
  for (const PackedRail& r : rails) {
    if (r.kind != "tram" || r.cable) continue;
    if (r.heights) continue;  // (on a viaduct: its own structure carries it)
    const std::vector<XZ> pts = unpackPoints(r.points);
    MeshBuilder out, strips;
    // the contact wire: along the track, a segment every few metres, sagging a little between the poles
    double s = 0;                // arc length along the whole line: the poles' spacing is measured on it
    double lastPole = -SPAN / 2; // where the last pole stood (or should have), along the line
    for (size_t i = 1; i < pts.size(); i++) {
      const XZ& a = pts[i - 1];
      const XZ& b = pts[i];
      const double L = jsHypot({b.x - a.x, b.z - a.z});
      if (L < 0.1) continue;
      const double n = jsMax(1, std::ceil(L / 6));
      for (double k = 0; k < n; k++) {
        const double t0 = k / n;
        const double t1 = (k + 1) / n;
        const XZ p0{a.x + (b.x - a.x) * t0, a.z + (b.z - a.z) * t0};
        const XZ p1{a.x + (b.x - a.x) * t1, a.z + (b.z - a.z) * t1};
        const double s0 = s, s1 = s + L / n;
        s = s1;
        const bool here = inRect((p0.x + p1.x) / 2, (p0.z + p1.z) / 2);
        auto sag = [&](double u) -> double { return -0.12 * jsSin(JS_PI * jsMin(1, (u - lastPole) / SPAN)); };
        if (here) {
          const double y0 = ground(p0.x, p0.z) + WIRE_Y + sag(s0);
          const double y1 = ground(p1.x, p1.z) + WIRE_Y + sag(s1);
          if (wires::WIRES_ON) wires::hang(strips, {p0.x, y0, p0.z}, {p1.x, y1, p1.z}, 0, wires::WIRE_TRAM, 1, wires::COPPER); else strut(out, {p0.x, y0, p0.z}, {p1.x, y1, p1.z}, 0.03, 0.03, WIRE, 0, false);
        }
        // a pole on the right of the track every span, its arm reaching over to the wire
        const double nx = (b.z - a.z) / L;
        const double nz = -(b.x - a.x) / L;
        const double px = p1.x + nx * 4.6;
        const double pz = p1.z + nz * 4.6;
        // (a pole whose spot is taken goes on along the track to the next clear one, up to half a span late)
        if (s1 - lastPole >= SPAN && (s1 - lastPole > SPAN * 1.5 || !(blocked && blocked(px, pz)))) {
          lastPole = s1;
          if (!here) continue;
          const double g = ground(px, pz);
          box(out, px, g + 3.9, pz, 0.12, 3.9, 0.12, POLE, 0);
          box(out, px, g + 0.3, pz, 0.22, 0.3, 0.22, POLE, 0);
          strut(out, {px, g + WIRE_Y + 0.55, pz}, {p1.x, ground(p1.x, p1.z) + WIRE_Y + 0.55, p1.z}, 0.06, 0.06, POLE, 0, false);
          strut(out, {px, g + WIRE_Y + 1.3, pz}, {p1.x + nx * 1.2, ground(p1.x, p1.z) + WIRE_Y + 0.6, p1.z + nz * 1.2}, 0.04, 0.04, POLE, 0, false);
          // the dropper from the arm down to the wire
          box(out, p1.x, ground(p1.x, p1.z) + WIRE_Y + 0.28, p1.z, 0.02, 0.27, 0.02, WIRE, 0);
        }
      }
    }
    if (out.indices.empty() && strips.indices.empty()) continue;
    RailMesh m; m.id = r.id; m.mesh = std::move(out); m.wire = std::move(strips);
    res.push_back(std::move(m));
  }
  return res;
}

}  // namespace overhead
}  // namespace geo
