// landmarks/paris/versailles/minor/fontaines-saint-louis.ts — the pieces the two Saint-Louis fountains share: the ashlar block,
// the arched niche wall and the flat window. `// fontaines-saint-louis.ts:N` tags. File-local names live in geo::fontaines_saint_louis_ts.
// Side channel: the ashlar shader tag (surfaceTag('ashlar')) is written only when CFG.tagAshlar is on, which it is not, so the
// port skips it: `ash` is a plain block.
#pragma once
#include <algorithm>
#include <cmath>

#include "kit.hpp"
#include "models.hpp"

namespace geo {

namespace fontaines_saint_louis_ts {
// fontaines-saint-louis.ts:19-20 colours
inline const Rgb STONE = hex("#f2e9d0");
inline const Rgb DARK = hex("#d9cfb4");
inline const Rgb RECESS = hex("#8a8270");
inline const Rgb LEAD = hex("#6e7378");
inline const Rgb GLASS = hex("#3a3c40");

// fontaines-saint-louis.ts:38 a block that carries the ashlar surface (tag off: a plain block)
inline void ash(MeshBuilder& out, double x0, double x1, double z0, double z1, double y0, double y1, const Rgb& c) {
  block(out, x0, x1, z0, z1, y0, y1, c);
}

// fontaines-saint-louis.ts:48 a wall pierced by a semicircular-headed niche in its front face (z = zf, facing -z)
struct ArchN {
  double hw, spring, crown, depth;
};
inline void archedWall(MeshBuilder& out, double x0, double x1, double zf, double d, double y0, double y1, const ArchN& n, const Rgb& c,
                       const Rgb& back) {
  const double cx = (x0 + x1) / 2, R = n.hw;
  const int slices = 10;
  // fontaines-saint-louis.ts:52-54 the piers, then the wall over the recess
  ash(out, x0, cx - R, zf, zf + d, y0, y1, c);
  ash(out, cx + R, x1, zf, zf + d, y0, y1, c);
  ash(out, cx - R, cx + R, zf + n.depth, zf + d, y0, y1, c);
  // fontaines-saint-louis.ts:56-60 the head: slices as tall as the arch leaves
  const double rise = n.crown - n.spring;
  for (int i = 0; i < slices; i++) {
    const double a = ((i + 0.5) / slices) * 2 - 1, xa = cx + a * R, w = R / slices;
    const double top = n.spring + rise * std::sqrt(std::max(0.0, 1 - a * a));
    ash(out, xa - w, xa + w, zf, zf + n.depth, top, y1, c);
  }
  // fontaines-saint-louis.ts:62-68 the recess back: a thin darker plate, then its slices under the head
  block(out, cx - R, cx + R, zf + n.depth - 0.02, zf + n.depth, y0, n.spring, back);
  for (int i = 0; i < slices; i++) {
    const double a = ((i + 0.5) / slices) * 2 - 1, xa = cx + a * R, w = R / slices;
    const double top = n.spring + rise * std::sqrt(std::max(0.0, 1 - a * a));
    block(out, xa - w, xa + w, zf + n.depth - 0.02, zf + n.depth, n.spring, top, back);
  }
}

// fontaines-saint-louis.ts:71 a flat dark window set into a face, with a stone surround (ax false = 'z', dir -1 default)
inline void window(MeshBuilder& out, double cx, double zf, double y0, double y1, double hw, bool axX = false, double dir = -1) {
  const double s = 0.05;
  if (!axX) {
    block(out, cx - hw - 0.12, cx + hw + 0.12, dir < 0 ? zf - 0.1 : zf, dir < 0 ? zf : zf + 0.1, y0 - 0.12, y1 + 0.16, shade(STONE, 1.05));
    block(out, cx - hw, cx + hw, dir < 0 ? zf - 0.1 - s : zf + 0.1, dir < 0 ? zf - 0.1 : zf + 0.1 + s, y0, y1, GLASS);
  } else {
    // cx is the z centre on a side face at x = zf
    block(out, dir < 0 ? zf - 0.1 : zf, dir < 0 ? zf : zf + 0.1, cx - hw - 0.12, cx + hw + 0.12, y0 - 0.12, y1 + 0.16, shade(STONE, 1.05));
    block(out, dir < 0 ? zf - 0.14 : zf, dir < 0 ? zf : zf + 0.14, cx - hw, cx + hw, y0, y1, GLASS);
  }
}

}  // namespace fontaines_saint_louis_ts
}  // namespace geo
