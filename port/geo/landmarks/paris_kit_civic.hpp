// landmarks/paris/kit/civic.ts — the Paris kit's civic building: civic_ts::Style/pickStyle (seeded), the axis (door, frontispiece, pavilions, clock,
// canopy, accent, flags), stoneLines, civic(). Line-by-line; `// civic.ts:N`. Stands on facade() (facade.hpp).
// `sign()` (the word over the door) is a no-op side channel (signage.hpp): a `word` changes no geometry, but the call is kept in place.
// stream() is the TS PRNG bit for bit (uint32 wrap = Math.imul / >>> 0; the one double step is the seed's own multiply).
#pragma once
#include "facade.hpp"
#include "kit.hpp"
#include "parts.hpp"
#include "signage.hpp"
#include "tower.hpp"

namespace geo {

// civic.ts:30-32 — Wall 'stone'|'brickStone'|'brick'|'render'|'concrete'|'glass'; Roof 'slate'|'mansard'|'terrace'; Centre 'door'|'frontispiece'|'pediment'|'portico'|'pavilions'
namespace civic_ts {  // geo::Style is facade.ts's; this one is civic.ts:55
struct Style {
  std::string ground, cornice, edge;   // ground plain|rusticated|arcade; cornice cornice|dentil|modillion|bracketed|none; edge parapet|balustrade
  bool quoins = false, attic = false, canopy = false, clock = false;
  std::optional<Windows> windows;      // null = the date's
  int hue = 0;
  std::optional<Windows> sides;        // null = the front's
  int accent = -1;
};
// Partial<civic_ts::Style> (`kit.style`): a key present overrides; windows/sides are themselves nullable, hence optional<optional>
struct StylePatch {
  std::optional<std::string> ground, cornice, edge;
  std::optional<bool> quoins, attic, canopy, clock;
  std::optional<std::optional<Windows>> windows, sides;
  std::optional<int> hue, accent;
};
}  // namespace civic_ts
// civic.ts:34
struct CivicSpec {
  std::string wall, windows, roof, centre;
  std::string word;          // '' = none
  int flag = 0;
  std::optional<double> storey, seed;
  std::optional<civic_ts::StylePatch> style;
};

namespace civic_ts {

// civic.ts:81 knobs: how often each variation comes up, 0–1
struct Odds { double accent, sides, rusticated, arcade, quoins, attic, balustrade, canopy, clock, windowSwap; };
inline constexpr Odds ODDS = {0.55, 0.45, 0.45, 0.18, 0.5, 0.3, 0.5, 0.6, 0.35, 0.4};

// civic.ts:84
inline const std::vector<Rgb>& ACCENTS() {
  static const std::vector<Rgb> a = {{0.85, 0.42, 0.18}, {0.25, 0.55, 0.42}, {0.2, 0.4, 0.65}, {0.9, 0.72, 0.2}, {0.72, 0.2, 0.22}, {0.55, 0.7, 0.75}};
  return a;
}

// civic.ts:87
inline const std::vector<Rgb>& PALETTES(const std::string& wall) {
  static const std::vector<Rgb> stone = {{1, 1, 1}, {1.02, 0.99, 0.93}, {0.97, 0.97, 0.98}, {1.03, 1, 0.9}};
  static const std::vector<Rgb> brickStone = {{1, 1, 1}, {1.12, 0.92, 0.84}, {0.88, 0.86, 0.9}, {1.2, 1.05, 0.85}};
  static const std::vector<Rgb> brick = {{1, 1, 1}, {1.25, 1.1, 0.9}, {0.85, 0.8, 0.85}, {1.1, 0.85, 0.75}};
  static const std::vector<Rgb> render = {{1, 1, 1}, {1.05, 0.95, 0.78}, {1.04, 0.9, 0.86}, {0.92, 0.97, 0.97}, {1.02, 1, 0.85}, {1.06, 0.88, 0.72}, {0.9, 0.95, 1.04}};
  static const std::vector<Rgb> concrete = {{1, 1, 1}, {1.03, 1, 0.94}, {0.95, 0.98, 1.02}, {1.06, 0.95, 0.85}, {1.04, 0.96, 0.9}};
  static const std::vector<Rgb> glass = {{1, 1, 1}, {0.9, 1, 1.05}, {1.05, 1.02, 0.95}};
  return wall == "stone" ? stone : wall == "brickStone" ? brickStone : wall == "brick" ? brick : wall == "render" ? render : wall == "concrete" ? concrete : glass;
}

}  // namespace civic_ts
using civic_ts::PALETTES;

// civic.ts:97 — a deterministic stream of numbers in [0,1) from the seed, one per call
struct Stream {
  uint32_t h;
  double operator()() {
    h = (h ^ (h >> 15)) * 0x2c1b3c6dU;
    const uint32_t m = (h ^ (h >> 7)) * 0x297a2d39U;
    h = h ^ (h + m);
    return (double)(h ^ (h >> 14)) / 4294967296.0;
  }
};
inline Stream stream(double seed) { return Stream{toUint32(seed * 2654435761.0 + 2654435769.0)}; }

// civic.ts:102 — what varies between two schools of one date, each drawn from the seed within what the wall and the date allow
inline civic_ts::Style pickStyle(const CivicSpec& s) {
  using civic_ts::ODDS;
  Stream r = stream(s.seed ? *s.seed : 0);
  const bool classical = s.wall == "stone" || s.wall == "brickStone";
  const bool modern = s.wall == "concrete" || s.wall == "glass" || s.wall == "render";
  std::vector<Windows> sw;
  const std::string& w = s.windows;
  if (w == "dressed") sw = {"pedimented", "segmental", "arched"};
  else if (w == "segmental") sw = {"arched", "dressed", "vertical"};
  else if (w == "wide") sw = {"vertical", "balanced", "arched"};
  else if (w == "horizontal") sw = {"continuous", "wide", "small", "vertical", "bays", "balanced"};
  else if (w == "balanced") sw = {"wide", "bays", "vertical", "horizontal", "small"};
  else if (w == "arched") sw = {"segmental", "dressed", "vertical"};
  else if (w == "continuous") sw = {"horizontal", "vertical", "wide"};
  else if (w == "vertical") sw = {"wide", "balanced", "continuous"};
  civic_ts::Style st;
  // (the TS object literal draws in key order; each `&&` stops drawing when its left side is false)
  if (classical && r() < ODDS.rusticated) st.ground = "rusticated";
  else if ((classical || s.wall == "brick") && r() < ODDS.arcade) st.ground = "arcade";
  else st.ground = "plain";
  if (classical) { static const char* C[4] = {"cornice", "dentil", "modillion", "bracketed"}; st.cornice = C[(int)std::floor(r() * 4)]; }
  else if (s.wall == "brick") st.cornice = r() < 0.5 ? "cornice" : "dentil";
  else st.cornice = "none";
  st.quoins = classical && s.wall == "stone" && r() < ODDS.quoins;
  st.attic = classical && s.roof != "mansard" && r() < ODDS.attic;
  st.edge = classical && r() < ODDS.balustrade ? "balustrade" : "parapet";
  if (!sw.empty() && r() < ODDS.windowSwap) st.windows = sw[(size_t)std::floor(r() * sw.size())];
  st.hue = (int)std::floor(r() * PALETTES(s.wall).size());
  st.canopy = modern && r() < ODDS.canopy;
  if (r() < ODDS.sides) {
    static const char* M[4] = {"small", "horizontal", "vertical", "balanced"};
    static const char* N[3] = {"small", "wide", "vertical"};
    const int k = (int)std::floor(r() * 4) % (modern ? 4 : 3);
    st.sides = modern ? M[k] : N[k];
  }
  if (modern && r() < ODDS.accent) st.accent = (int)std::floor(r() * civic_ts::ACCENTS().size());
  else st.accent = -1;
  st.clock = classical && s.centre != "door" && r() < ODDS.clock;
  if (s.style) {  // { ...st, ...s.style }
    const civic_ts::StylePatch& p = *s.style;
    if (p.ground) st.ground = *p.ground;
    if (p.cornice) st.cornice = *p.cornice;
    if (p.edge) st.edge = *p.edge;
    if (p.quoins) st.quoins = *p.quoins;
    if (p.attic) st.attic = *p.attic;
    if (p.canopy) st.canopy = *p.canopy;
    if (p.clock) st.clock = *p.clock;
    if (p.windows) st.windows = *p.windows;
    if (p.sides) st.sides = *p.sides;
    if (p.hue) st.hue = *p.hue;
    if (p.accent) st.accent = *p.accent;
  }
  return st;
}

namespace civic_ts {

inline const Rgb STONE = {0.84, 0.81, 0.73};  // civic.ts:128
inline const Rgb DOOR = {0.1, 0.17, 0.16};
inline const Rgb DEEP = {0.13, 0.13, 0.14};
inline const Rgb SLATE = {0.3, 0.33, 0.37};
struct WallRow { Material shaft, base; Rgb trim; };
// civic.ts:132
inline WallRow WALL(const std::string& w) {
  if (w == "stone") return {"limestone", "limestone", STONE};
  if (w == "brickStone") return {"brick", "limestone", STONE};
  if (w == "brick") return {"dark-brick", "dark-stone", {0.62, 0.58, 0.5}};
  if (w == "render") return {"stucco", "stucco", {0.72, 0.7, 0.65}};
  if (w == "concrete") return {"precast", "concrete", {0.6, 0.6, 0.58}};
  return {"glass", "concrete", {0.55, 0.57, 0.58}};
}

// civic.ts:153 — the tricolour on its bracket, from the wall out and up, in the frame of a part facing +z
inline void flag(MeshBuilder& q, double x, double y, bool eu) {
  const Rgb pole = {0.1, 0.1, 0.11};
  const V3 tip = {x, y + 2.6, 1.7};
  strut(q, {x, y, 0.02}, tip, 0.06, 0.06, pole);
  const double h = 1.05;
  auto band = [&](double a, double b, const Rgb& c) { box(q, x + (a + b) / 2, y + 2.2 - h / 2, 1.2, (b - a) / 2, h / 2, 0.012, c); };
  if (eu) { band(0.05, 1.65, {0.1, 0.2, 0.55}); } else {
    band(0.05, 0.58, {0.05, 0.18, 0.5});
    band(0.58, 1.12, {0.95, 0.95, 0.93});
    band(1.12, 1.65, {0.82, 0.12, 0.14});
  }
}

// civic.ts:170 — a flat disc facing +z, a dozen sides
inline void cylinderFace(MeshBuilder& q, double x, double y, double z, double r, const Rgb& c) {
  const int N = 12;
  for (int k = 0; k < N; k += 2) {
    auto p = [&](int j) -> V3 { return {x + r * jsCos(((double)j / N) * M_PI * 2), y + r * jsSin(((double)j / N) * M_PI * 2), z}; };
    q.quad({{{x, y, z}, p(k), p(k + 1), p(k + 2)}}, {0, 0, 1}, {{{0.5, 0.5}, {1, 0.5}, {1, 1}, {0.5, 1}}}, c, 0);
  }
}

// civic.ts:178
inline void gable(MeshBuilder& q, double w, double y, double h, double d, const Rgb& c) {
  const V3 a = {-w, y, d}, b = {w, y, d}, t = {0, y + h, d};
  const double nx = h, ny = w, l = jsHypot({nx, ny});
  q.quad({{a, b, t, t}}, {0, 0, 1}, {{{0, 0}, {1, 0}, {0.5, 1}, {0.5, 1}}}, c, 0);
  q.quad({{b, {w, y, 0}, {0, y + h, 0}, t}}, {nx / l, ny / l, 0}, UVQ, SLATE, 0);
  q.quad({{{-w, y, 0}, a, t, {0, y + h, 0}}}, {-nx / l, ny / l, 0}, UVQ, SLATE, 0);
  box(q, 0, y - 0.2, d / 2 + 0.05, w + 0.2, 0.2, d / 2 + 0.1, c);
}

// civic.ts:188 — The axis, in the frame of a part facing +z with its foot at the middle of the wall.
inline void axis(MeshBuilder& q, const CivicSpec& s, const civic_ts::Style& st, double L, double H, double groundH, const Rgb& trim, double grade) {
  const double doorW = jsMin(2.6, L / 5), doorH = jsMin(3.4, groundH - 0.5);
  const double proud = s.centre == "door" ? 0.14 : 0.6;
  if (s.centre == "frontispiece" || s.centre == "pediment" || s.centre == "portico") {
    const double w = jsMin(L * 0.2, 6);
    box(q, 0, H / 2, proud / 2, w, H / 2, proud / 2, trim);
    box(q, 0, H + 0.25, proud / 2 + 0.1, w + 0.25, 0.25, proud / 2 + 0.2, trim);
    for (int f = 1; f * 4.2 < H - 2; f++) {
      const double xs[3] = {-w * 0.55, 0, w * 0.55};
      for (double x : xs) box(q, x, f * 4.2 + 1.5, proud + 0.015, 0.62, 1.3, 0.015, DEEP);
    }
    if (s.centre != "frontispiece") gable(q, w + 0.2, H + 0.5, jsMin(2.6, w * 0.45), proud + 0.3, trim);
    if (s.centre == "portico") {
      for (int k = 0; k < 4; k++) {
        const double x = -w * 0.85 + (k * w * 1.7) / 3;
        box(q, x, grade + (groundH * 1.6) / 2, proud + 1.4, 0.32, (groundH * 1.6) / 2, 0.32, trim);
      }
      box(q, 0, grade + groundH * 1.6 + 0.3, proud + 0.7, w, 0.3, 1.1, trim);
    }
  }
  if (s.centre == "pavilions") {
    const double w = jsMin(L * 0.12, 5);
    for (double sgn : {-1.0, 1.0}) {
      const double x = sgn * (L / 2 - w);
      box(q, x, (H + 2) / 2, 0.3, w, (H + 2) / 2, 0.3, trim);
      for (int f = 1; f * 4.2 < H - 1; f++) for (double dx : {-w * 0.45, w * 0.45}) box(q, x + dx, f * 4.2 + 1.5, 0.615, 0.6, 1.3, 0.015, DEEP);
      box(q, x, H + 2.2, 0.3, w + 0.2, 0.2, 0.5, trim);
    }
  }
  if (st.clock && s.centre != "door") {
    const double cy = s.centre == "frontispiece" || s.centre == "pavilions" ? H - 1.4 : H + 1.3;
    const double r = jsMin(0.9, L * 0.03);
    if (s.centre == "pavilions" || cy < H) box(q, 0, cy, (s.centre == "pavilions" ? 0.14 : proud) + 0.02, r + 0.15, r + 0.15, 0.02, trim);
    cylinderFace(q, 0, cy, (s.centre == "pavilions" ? 0.14 : proud + (cy > H ? 0.3 : 0)) + 0.05, r, {0.93, 0.92, 0.86});
    box(q, 0, cy + r * 0.3, (s.centre == "pavilions" ? 0.14 : proud + (cy > H ? 0.3 : 0)) + 0.07, 0.04, r * 0.3, 0.01, DEEP);
    box(q, r * 0.22, cy, (s.centre == "pavilions" ? 0.14 : proud + (cy > H ? 0.3 : 0)) + 0.07, r * 0.22, 0.035, 0.01, DEEP);
  }
  if (st.canopy && s.centre == "door") {
    const double cw = jsMin(L * 0.18, 4.5), cd = 2.2, cy = grade + jsMin(3.4, groundH - 0.5) + 0.35;
    box(q, 0, cy, cd / 2 + 0.1, cw, 0.14, cd / 2, {0.7, 0.7, 0.68});
    for (double sx : {-1.0, 1.0}) box(q, sx * (cw - 0.3), grade + (cy - grade) / 2, cd - 0.2, 0.05, (cy - grade) / 2, 0.05, {0.2, 0.2, 0.22});
  }
  if (st.accent >= 0) {
    const Rgb c = ACCENTS()[st.accent];
    const double dh = jsMin(3.4, groundH - 0.5);
    box(q, 0, grade + dh + 0.25, proud + 0.2, jsMin(2.6, L / 5) / 2 + 0.6, 0.25, 0.04, c);
    const double sx = jsMin(L * 0.3, 7);
    if ((st.windows ? *st.windows : s.windows) != "bays") for (int f = 1; f * groundH < H - 1; f++) box(q, sx, f * groundH + groundH * 0.5, 0.06, 0.9, groundH * 0.32, 0.04, c);
  }
  const double y = grade;
  const double frameW = doorW / 2 + jsMin(1.6, L * 0.05);
  box(q, 0, y + (doorH + 1.4) / 2, proud + 0.08, frameW, (doorH + 1.4) / 2, 0.08, trim);
  box(q, 0, y + doorH / 2, proud + 0.17, doorW / 2, doorH / 2, 0.02, DOOR);
  box(q, 0, y + doorH + 1.5, proud + 0.2, frameW + 0.3, 0.13, 0.22, trim);
  box(q, 0, y + 0.1, proud + 0.6, doorW / 2 + 0.7, 0.1, 0.6, trim);
  const double flagY = y + doorH + 1.65;
  if (s.flag) flag(q, s.flag == 2 ? -1.9 : -0.85, flagY, false);
  if (s.flag == 2) flag(q, 0.25, flagY, true);
}

// civic.ts:255 — What brick wears: a band of stone at each floor, a chain of it up each outer corner.
inline void stoneLines(MeshBuilder& out, const Ring& ring, double H, double groundH, double n, const Rgb& trim) {
  const double tag = surfaceTag("ashlar");
  const int N = (int)ring.size();
  for (int i = 0; i < N; i++) {
    const EdgeAt e = edgeAt(ring, i);
    if (e.L < 3) continue;
    auto at = [&](double u, double o) -> P2 { return {e.mid.x + e.tx * u + e.nx * o, e.mid.z + e.tz * u + e.nz * o}; };
    for (int f = 1; f < n; f++) {
      const P2 c = at(0, 0.04);
      boxAlong(out, c.x, groundH * f, c.z, e.L / 2, 0.13, 0.05, e.heading, trim, tag);
    }
    const int ends[2] = {0, 1};
    const double us[2] = {-1, 1};
    for (int k = 0; k < 2; k++) {
      const int end = ends[k];
      const double u = us[k];
      const EdgeAt other = edgeAt(ring, (i + (end ? 1 : N - 1)) % N);
      const double cross = end ? e.tx * other.tz - e.tz * other.tx : other.tx * e.tz - other.tz * e.tx;
      if (cross <= 0.3) continue;
      const P2 c = at(u * (e.L / 2 - 0.4), 0.05);
      boxAlong(out, c.x, H / 2, c.z, 0.4, H / 2, 0.06, e.heading, trim, tag);
    }
  }
}

}  // namespace civic_ts

// civic.ts:142 — The edge the front is on: the longest of those facing +z, where the manifest's `front` turned the building.
inline int frontEdge(const Ring& ring) {
  int best = -1, any = 0;
  double bestL = 0, anyL = 0;
  for (int i = 0; i < (int)ring.size(); i++) {
    const EdgeAt e = edgeAt(ring, i);
    if (e.L > anyL) { anyL = e.L; any = i; }
    if (e.nz > 0.6 && e.L > bestL) { bestL = e.L; best = i; }
  }
  return best >= 0 && bestL > 5 ? best : any;
}

// civic.ts:276
inline void civic(MeshBuilder& out, const Fit& fit, const CivicSpec& s) {
  using namespace civic_ts;
  const size_t from = out.colors.size();
  const Ring ring = towerRing(fit);
  const double H = fit.height > 3 ? fit.height : 12;
  const double storey = s.storey ? *s.storey : 4.2;
  const double n = jsMax(1, jsRound(H / storey));
  const WallRow m = WALL(s.wall);
  const bool stoneish = s.wall == "stone" || s.wall == "brickStone";
  double perimeter = 0;
  for (int i = 0; i < (int)ring.size(); i++) perimeter += edgeAt(ring, i).L;
  const civic_ts::Style st = pickStyle(s);
  const Windows want = st.windows ? *st.windows : s.windows;
  const bool moulded = want == "segmental" || want == "dressed" || want == "pedimented";
  const Windows windows = moulded && (perimeter / 3.8) * n > 200 ? "wide" : want;
  const double groundH = H / n;
  const bool attic = st.attic && n >= 3;
  const double shaftN = jsMax(1, (n >= 2 ? n - 1 : 1) - (attic ? 1 : 0));
  FacadeSpec spec;
  if (!(n < 2)) {
    Ground g;
    if (st.ground == "rusticated") { g.kind = "rusticated"; g.storeys = 1; g.material = m.base; }
    else if (st.ground == "arcade") {
      g.kind = "arcade"; g.arches = jsMax(3, jsRound(edgeAt(ring, frontEdge(ring)).L / 4.5)); g.storeys = 1; g.material = m.base; g.on = On{On::num, frontEdge(ring)};
    } else { g.kind = "plain"; g.storeys = 1; g.material = m.base; }
    spec.ground = g;
  }
  Shaft sh; sh.storeys = shaftN; sh.windows = st.sides ? *st.sides : windows; sh.material = m.shaft;
  if (st.sides) sh.by = {{On{On::num, frontEdge(ring)}, windows, m.shaft}};
  spec.shaft = sh;
  if (attic) { Top t; t.kind = "attic"; t.storeys = 1; t.material = m.base; spec.top = t; }
  Bands b; b.aboveGround = stoneish ? "cornice" : "string"; b.belowTop = attic ? "cornice" : ""; b.top = st.cornice == "none" ? "" : st.cornice;
  spec.bands = b;
  Crown cr;
  if (s.roof == "terrace") {
    if (st.edge == "balustrade") { cr.kind = "balustrade"; cr.height = 0.9; cr.pier = true; }
    else { cr.kind = "parapet"; cr.height = s.wall == "glass" ? 0.3 : 0.7; }
  } else if (s.roof == "mansard") { cr.kind = "mansard"; cr.height = 3.2; cr.inset = 1.1; cr.colour = SLATE; cr.dormers = 3; }
  else { cr.kind = "hip"; cr.height = jsMin(4.5, 2 + fit.hz * 0.2); cr.inset = 0.3; cr.colour = SLATE; }
  spec.crown = cr;
  if (st.quoins) {
    FacadeFrame fr; FrameVerticals v; v.kind = "quoins"; v.width = 0.8; v.at = "corners"; fr.verticals = v; fr.recess = 0; fr.material = m.base;
    spec.frame = fr;
  }
  spec.material = m.shaft;
  facade(out, fit, spec);
  if (s.wall == "brickStone" || s.wall == "brick") stoneLines(out, ring, H, groundH, n, m.trim);
  const int i = frontEdge(ring);
  const EdgeAt e = edgeAt(ring, i);
  MeshBuilder q;
  axis(q, s, st, e.L, H, groundH, m.trim, fit.grade ? *fit.grade : 0);
  placed(out, q, e.heading, e.mid.x, e.mid.z);
  if (!s.word.empty()) {
    SignSpec ss; ss.type = "flat"; ss.text = s.word;
    ss.h = jsMin(0.6, (jsMin(e.L * 0.2, 4) * 2 + 2) / jsMax(4, (double)s.word.size()) / 0.62);  // (TS: word.length, UTF-16 units; the sign draws nothing)
    ss.face = "engraved"; ss.colour = Rgb{0.13, 0.13, 0.14}; ss.lit = "none"; ss.standoff = s.centre == "door" ? 0.2 : 0.8;
    SignPlace sp; sp.ring = ring; sp.edge = i; sp.y = (fit.grade ? *fit.grade : 0) + jsMin(3.4, groundH - 0.5) + 0.72;
    sign(out, ss, sp);
  }
  const double t = 0.95 + (double)toUint32((s.seed ? *s.seed : 0) * 2654435761.0) / 4294967296.0 * 0.1;
  const std::vector<Rgb>& pal = PALETTES(s.wall);
  const Rgb hue = pal[(size_t)st.hue % pal.size()];
  for (size_t k = from; k < out.colors.size(); k += 4) {
    auto& c = out.colors;
    const bool dark = c[k] + c[k + 1] + c[k + 2] < 0.75;
    for (int j = 0; j < 3; j++) c[k + j] = jsMin(1, c[k + j] * t * (dark ? 1 : hue[j]));
  }
}

}  // namespace geo
