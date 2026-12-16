// landmarks/paris/batch7/institutes.ts — batch 7's institutes, line-by-line. `// batch7/institutes.ts:N` tags on every block.
// The three ready rows: institutArt, institutOceano (both tower() specs), ircamTower (plain blocks and quads).
// No side channels here: no sign(), clocks, water or decks. File-local names live in geo::batch7_institutes_ts.
#pragma once
#include <array>
#include <string>
#include <vector>
#include "fit.hpp"
#include "kit.hpp"
#include "models.hpp"
#include "tower.hpp"

namespace geo {

namespace batch7_institutes_ts {  // institutes.ts file-local names
// institutes.ts:10
inline const std::array<V2, 4> UV = {{{0, 0}, {1, 0}, {1, 1}, {0, 1}}};
}  // namespace batch7_institutes_ts

namespace batch7_institutes {
using namespace batch7_institutes_ts;

// institutes.ts:15 — institutArt: a red brick block, an arcade of arched windows, a terracotta frieze and a parapet
inline void institutArt(MeshBuilder& out, const Fit& fit) {
  TowerSpec s;
  s.height = 20;
  s.roof = hex("#2f2723");
  {
    Tier t;
    t.to = 0.68;
    t.face.kind = FaceKind::punched;
    t.face.wall = hex("#7c3f2c");
    t.face.glass = hex("#1f2428");
    t.face.floor = 13.6 / 2;
    t.face.pitch = 4.4;
    t.face.solid = 0.5;
    t.face.arched = true;
    t.face.material = "brick";
    s.tiers.push_back(t);
  }
  {
    Tier t;
    t.to = 0.84;
    t.face.kind = FaceKind::blank;
    t.face.wall = hex("#ab8f70");
    t.face.material = "ashlar";
    t.cornice = TierCornice{0.35, 0.4, hex("#b39a7c")};
    s.tiers.push_back(t);
  }
  {
    Tier t;
    t.to = 1;
    t.face.kind = FaceKind::punched;
    t.face.wall = hex("#7c3f2c");
    t.face.glass = hex("#1f2428");
    t.face.floor = 3.2;
    t.face.pitch = 2.6;
    t.face.solid = 0.6;
    t.face.material = "brick";
    s.tiers.push_back(t);
  }
  Crown c;
  c.kind = "parapet";
  c.height = 0.9;
  c.colour = hex("#5a3324");
  s.crown = c;
  tower(out, fit, s);
}

// institutes.ts:26 — institutOceano: a stone base, a brick palazzo of arched windows, a deep cornice and a hip roof
inline void institutOceano(MeshBuilder& out, const Fit& fit) {
  TowerSpec s;
  s.height = 16;
  s.roof = hex("#5d4b42");
  BaseSpec b;
  b.height = 4.2;
  b.face.kind = FaceKind::punched;
  b.face.wall = hex("#a89c84");
  b.face.glass = hex("#22272b");
  b.face.floor = 4.2;
  b.face.pitch = 3.6;
  b.face.solid = 0.6;
  b.face.material = "ashlar";
  s.base = b;
  {
    Tier t;
    t.to = 1;
    t.face.kind = FaceKind::punched;
    t.face.wall = hex("#8a5140");
    t.face.glass = hex("#1f2428");
    t.face.floor = 6;
    t.face.pitch = 4.2;
    t.face.solid = 0.5;
    t.face.arched = true;
    t.face.material = "brick";
    t.cornice = TierCornice{0.9, 0.6, hex("#a89c84")};
    s.tiers.push_back(t);
  }
  Crown c;
  c.kind = "hip";
  c.height = 3;
  c.inset = 0.6;
  c.colour = hex("#4f3327");
  s.crown = c;
  tower(out, fit, s);
}

// institutes.ts:36 — ircamTower: a terracotta drum in a steel frame, a glazed stair on one side, about 25 m tall
inline void ircamTower(MeshBuilder& out, const Fit& /*fit*/) {
  const double H = 25, w = 5.5;
  const Rgb TERRA = hex("#a8573a"), STEEL = hex("#5d6468"), GLASS = hex("#2a3338");
  const double T = surfaceTag("terracotta"), M = surfaceTag("metal"), G = surfaceTag("glass");
  block(out, -w, w, -w, w, 0, H, shade(TERRA, 0.86));
  block(out, -w - 0.2, w + 0.2, -w - 0.2, w + 0.2, H, H + 0.5, STEEL);
  // each face: terracotta in the frame's bays, and the slot of glass down one side
  const std::array<std::array<double, 4>, 4> faces = {{{0, -1, 1, 0}, {1, 0, 0, 1}, {0, 1, -1, 0}, {-1, 0, 0, -1}}};
  for (const auto& f : faces) {
    const double nx = f[0], nz = f[1], tx = f[2], tz = f[3];
    auto P = [&](double u, double y, double o) -> V3 { return {nx * (w + o) + tx * u, y, nz * (w + o) + tz * u}; };
    const V3 n = {nx, 0, nz};
    for (int k = 0; k < 8; k++) {
      const double y0 = k * (H / 8), y1 = y0 + H / 8;
      for (int c = 0; c < 4; c++) {
        const double u0 = -w + c * (2 * w / 4), u1 = u0 + 2 * w / 4;
        // (one column of bays is the glazed stair)
        const bool glazed = c == 1;
        out.quad({{P(u0 + 0.12, y0 + 0.12, 0.1), P(u1 - 0.12, y0 + 0.12, 0.1), P(u1 - 0.12, y1 - 0.12, 0.1), P(u0 + 0.12, y1 - 0.12, 0.1)}}, n, UV,
                 glazed ? GLASS : shade(TERRA, 0.92 + ((k * 3 + c) % 4) * 0.05), glazed ? G : T);
      }
      out.quad({{P(-w, y0 - 0.08, 0.2), P(w, y0 - 0.08, 0.2), P(w, y0 + 0.08, 0.2), P(-w, y0 + 0.08, 0.2)}}, n, UV, STEEL, M);
    }
    for (int c = 0; c <= 4; c++) {
      const double u = -w + c * (2 * w / 4);
      out.quad({{P(u - 0.08, 0, 0.2), P(u + 0.08, 0, 0.2), P(u + 0.08, H, 0.2), P(u - 0.08, H, 0.2)}}, n, UV, STEEL, M);
    }
  }
}

}  // namespace batch7_institutes
}  // namespace geo
