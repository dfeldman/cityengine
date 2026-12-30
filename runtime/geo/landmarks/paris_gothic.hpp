// landmarks/paris/monuments/gothic.ts — the rest of the Gothic kit (gothic.hpp has the Frame, windows, rose, balustrade, pinnacle, flyer,
// portal). Here: boxFaces :583, frameAt :593, turned :598, gable :615, buttress :643, flank :690, chevet :716, flyers :767, spire :781,
// louvred :834, blindArcade :843, engaged :868, entablature :898, volute :954. Line-by-line; `// gothic.ts:N`. Names live in geo::gothic.
// (Order is gothic::Order: geo::Order is facade.hpp's ColumnOrder, so callers qualify it.)
#pragma once
#include <optional>
#include <vector>
#include "gothic.hpp"

namespace geo {
namespace gothic {

// gothic.ts:583 The four faces of a box as frames, for the things put round a tower: u0, u1 along it, m its middle.
struct BoxFace { Face f; Frame fr; double u0, u1, m; };
inline std::vector<BoxFace> boxFaces(MeshBuilder& out, double x0, double x1, double z0, double z1,
                                     const std::vector<Face>& only = {Face::mz, Face::pz, Face::mx, Face::px}) {
  std::vector<BoxFace> r;
  for (Face f : only) {
    const bool along = f == Face::mz || f == Face::pz;
    const double plane = f == Face::mz ? z0 : f == Face::pz ? z1 : f == Face::mx ? x0 : x1;
    const double u0 = along ? x0 : z0;
    const double u1 = along ? x1 : z1;
    r.push_back({f, faceFrame(out, f, plane), u0, u1, (u0 + u1) / 2});
  }
  return r;
}

// gothic.ts:593 The same frame `d` further out: for what stands on a pier's or a frontispiece's face.
inline Frame frameAt(const Frame& fr, double d) {
  Frame f;
  f.out = fr.out;
  f.n = fr.n;
  f.t = fr.t;
  const auto P = fr.P;
  f.P = [P, d](double u, double y, double dd) -> V3 { return P(u, y, d + dd); };
  return f;
}

// gothic.ts:598 Draws in a frame long along z, front at -z, and stands the result long along x with its front at -x.
template <class Draw>
inline void turned(MeshBuilder& out, Draw draw) {
  MeshBuilder q;
  draw(q);
  const uint32_t base = (uint32_t)(out.positions.size() / 3);
  // (x, z) -> (z, -x): a quarter turn, which keeps a face's winding
  for (size_t i = 0; i < q.positions.size(); i += 3) {
    out.positions.push_back(q.positions[i + 2]);
    out.positions.push_back(q.positions[i + 1]);
    out.positions.push_back(-q.positions[i]);
    out.normals.push_back(q.normals[i + 2]);
    out.normals.push_back(q.normals[i + 1]);
    out.normals.push_back(-q.normals[i]);
  }
  for (double u : q.uvs) out.uvs.push_back(u);
  for (double c : q.colors) out.colors.push_back(c);
  for (uint32_t i : q.indices) out.indices.push_back(base + i);
}

// gothic.ts:615 A GABLE on a wall, its foot y0, `w` across and `h` high at `u`: the wall's triangle, the coping, a finial, crockets.
struct GableOpts { std::optional<double> d; std::optional<Rgb> trim; std::optional<double> finial; int crockets = 0; std::optional<double> back; };
inline void gable(const Frame& fr, double u, double y0, double w, double h, const Rgb& stone, const GableOpts& o = {}) {
  const double d = o.d ? *o.d : 0.08;
  const Rgb trim = o.trim ? *o.trim : shade(stone, 1.05);
  const double back = o.back ? *o.back : -0.5;
  const double hw = w / 2;
  const UP top{u, y0 + h};
  fr.out->quad({{fr.P(u - hw, y0, d), fr.P(u + hw, y0, d), fr.P(u, y0 + h, d), fr.P(u, y0 + h, d)}}, fr.n, UVQ, stone, FIXED);
  const double L = jsHypot({hw, h});
  for (double s : {-1.0, 1.0}) {
    const UP foot{u + s * (hw + 0.28), y0 - 0.12};
    bar(fr, foot, top, 0.5, d + 0.22, trim);
    // the coping's top, running back along the roof
    const double up = 0.27;
    fr.out->quad({{fr.P(foot[0], foot[1] + up, d + 0.22), fr.P(top[0], top[1] + up, d + 0.22), fr.P(top[0], top[1] + up, back), fr.P(foot[0], foot[1] + up, back)}},
                 {fr.t[0] * s * (h / L), hw / L, fr.t[2] * s * (h / L)}, UVQ, shade(trim, 1.05), FIXED);
    for (int i = 1; i <= o.crockets; i++) {
      const double t = (double)i / (o.crockets + 1);
      const double cu = foot[0] + (top[0] - foot[0]) * t + s * 0.2;
      const double cy = foot[1] + (top[1] - foot[1]) * t + 0.34;
      boxOn(fr, cu - 0.14, cu + 0.14, cy, cy + 0.3, d, d + 0.28, trim);
    }
  }
  if (!(o.finial && *o.finial == 0)) {
    const V3 fp = fr.P(u, 0, d * 0.5);
    gothic::pinnacle(*fr.out, fp[0], fp[2], y0 + h + 0.15, o.finial ? *o.finial : h * 0.22, std::max(0.22, h * 0.035), trim);
  }
}

// gothic.ts:643 A stepped BUTTRESS up a wall at u: stages each set back, weathered with a slope at each set-off. 10 triangles a stage.
inline void buttress(const Frame& fr, double u, double y0, double y1, double w, double d, const Rgb& stone, int stages = 3) {
  const double hw = w / 2;
  const double h = (y1 - y0) / stages;
  for (int i = 0; i < stages; i++) {
    const double a = y0 + h * i;
    const double b = a + h;
    const double dd = d * (1 - (double)i / stages);
    const double next = d * (1 - (double)(i + 1) / stages);
    const double wash = std::min(0.9, h * 0.25);
    rect(fr, u - hw, u + hw, a, b - wash, dd, stone);
    for (double s : {-1.0, 1.0}) {
      const V3 nn{fr.t[0] * s, 0, fr.t[2] * s};
      const V3 p0 = fr.P(u + s * hw, a, 0);
      const V3 p1 = fr.P(u + s * hw, a, dd);
      const V3 p2 = fr.P(u + s * hw, b - wash, dd);
      const V3 p3 = fr.P(u + s * hw, b, next);
      const V3 p4 = fr.P(u + s * hw, b, 0);
      fr.out->quad(s > 0 ? std::array<V3, 4>{{p0, p1, p2, p4}} : std::array<V3, 4>{{p4, p2, p1, p0}}, nn, UVQ, shade(stone, 0.84), FIXED);
      fr.out->quad(s > 0 ? std::array<V3, 4>{{p2, p3, p4, p2}} : std::array<V3, 4>{{p2, p4, p3, p2}}, nn, UVQ, shade(stone, 0.84), FIXED);
    }
    // the set-off's wash, catching the sky
    const double L = jsOr1(jsHypot({wash, dd - next}));
    fr.out->quad({{fr.P(u - hw, b - wash, dd), fr.P(u + hw, b - wash, dd), fr.P(u + hw, b, next), fr.P(u - hw, b, next)}},
                 {fr.n[0] * (wash / L), (dd - next) / L, fr.n[2] * (wash / L)}, UVQ, shade(stone, 1.08), FIXED);
  }
}

// gothic.ts:669
struct FlankOpts {
  Rgb stone{}, glass{};
  double y0 = 0, h = 0;   // the window's sill and height
  Head head = Head::pointed;
  int lights = 2;
  double share = 0.62;    // the window's width as a share of the bay
  bool far = true;
  struct Butt { double y1, d; std::optional<double> w; double pinnacle = 0; int stages = 3; };
  std::optional<Butt> buttress;   // a buttress at every division (none if absent), with a pinnacle of this height on it
  double plinth = 0;      // the plinth's height (truthy), a string course under the windows, a cornice at this y (truthy)
  bool string = false;
  double cornice = 0;
};

// gothic.ts:690 A FLANK: `n` bays from u0 to u1 on a wall, a window in each, buttresses at the divisions, plinth, sill course, cornice.
inline void flank(const Frame& fr, double u0, double u1, int n, const FlankOpts& o) {
  const double bay = (u1 - u0) / n;
  const Rgb trim = shade(o.stone, 1.05);
  const double w = bay * o.share;
  for (int i = 0; i < n; i++) {
    Tracery t;
    t.stone = o.stone; t.glass = o.glass; t.head = o.head; t.lights = o.lights; t.far = o.far;
    traceryWindow(fr, u0 + bay * (i + 0.5), o.y0, w, o.h, t);
  }
  if (o.plinth) boxOn(fr, u0, u1, 0, o.plinth, 0, 0.28, shade(o.stone, 0.92));
  if (o.string) boxOn(fr, u0, u1, o.y0 - 0.35, o.y0 - 0.12, 0, 0.14, trim);
  if (o.cornice) boxOn(fr, u0 - 0.05, u1 + 0.05, o.cornice - 0.45, o.cornice + 0.05, 0, 0.42, trim, true);
  if (o.buttress) {
    const FlankOpts::Butt& b = *o.buttress;
    for (int i = 0; i <= n; i++) {
      const double u = u0 + bay * i;
      buttress(fr, u, 0, b.y1, b.w ? *b.w : std::min(1.1, bay * 0.2), b.d, o.stone, b.stages);
      if (b.pinnacle) {
        const V3 q = fr.P(u, 0, b.d * 0.34);
        gothic::pinnacle(*fr.out, q[0], q[2], b.y1 - 0.1, b.pinnacle, (b.w ? *b.w : 1) * 0.4, trim);
      }
    }
  }
}

// gothic.ts:716 A POLYGONAL CHEVET round (cx, cz), its round end to +z: `n` facets of a half-ring radius r, walls y0 to the eaves, windows,
// corner buttresses, the half-cone of slate up to `ridge` (or a lean-to); `rad` corners carry a flyer back to the wall.
struct ChevetOpts {
  int n = 7;
  struct Win { double y0, h; int lights = 2; Head head = Head::pointed; bool far = true; };
  std::optional<Win> win;
  double butt = 0;
  struct Rad { double out, y0, y1, to; };
  std::optional<Rad> rad;
  bool lean = false;
  bool cornice = true;
};
inline void chevet(MeshBuilder& out, double cx, double cz, double r, double y0, double eaves, double ridge, const Rgb& stone, const Rgb& slate, const Rgb& glass,
                   const ChevetOpts& o = {}) {
  const int n = o.n;
  auto P = [&](double i, double rr) -> P2 {
    const double a = -M_PI / 2 + (i / n) * M_PI;
    return P2{cx + jsSin(a) * rr, cz + jsCos(a) * rr};
  };
  const P2 inner{cx, cz};
  const double eave = 0.35;
  for (int i = 0; i < n; i++) {
    const P2 a = P(i, r);
    const P2 b = P(i + 1, r);
    const EdgeFrame fr = edgeFrame(out, a, b, inner);
    rect(fr, 0, fr.L, y0, eaves, 0, stone);
    if (o.win) {
      Tracery t;
      t.stone = stone; t.glass = glass; t.head = o.win->head; t.lights = o.win->lights; t.far = o.win->far;
      traceryWindow(fr, fr.L / 2, o.win->y0, fr.L * 0.62, o.win->h, t);
    }
    if (o.cornice) boxOn(fr, 0, fr.L, eaves - 0.45, eaves + 0.05, 0, 0.34, shade(stone, 1.05), true);
    const P2 a2 = P(i, r + eave);
    const P2 b2 = P(i + 1, r + eave);
    const double mx = (a.x + b.x) / 2 - cx;
    const double mz = (a.z + b.z) / 2 - cz;
    const double l = jsOr1(jsHypot({mx, mz}));
    if (o.lean) {
      // a lean-to, up to `ridge` at a ring of r x 0.55: the chapels' ring against the wall behind
      const P2 a3 = P(i, r * 0.55);
      const P2 b3 = P(i + 1, r * 0.55);
      out.quad({{V3{a2.x, eaves, a2.z}, V3{b2.x, eaves, b2.z}, V3{b3.x, ridge, b3.z}, V3{a3.x, ridge, a3.z}}}, {mx / l * 0.5, 0.86, mz / l * 0.5}, UVQ, slate, FIXED);
    } else {
      out.quad({{V3{a2.x, eaves, a2.z}, V3{b2.x, eaves, b2.z}, V3{cx, ridge, cz}, V3{cx, ridge, cz}}}, {mx / l * 0.7, 0.72, mz / l * 0.7}, UVQ, slate, FIXED);
    }
  }
  for (int i = 0; i <= n; i++) {
    const P2 a = P(i, r);
    const double ux = (a.x - cx) / r;
    const double uz = (a.z - cz) / r;
    if (o.butt) {
      // a corner's buttress: a pier stood on the corner, turned to the radius
      const P2 p{a.x + ux * o.butt * 0.5, a.z + uz * o.butt * 0.5};
      prism(out, p.x, p.z, y0, eaves - 1.4, o.butt * 0.72, 4, stone, FIXED, o.butt * 0.5, false);
    }
    if (o.rad && i > 0 && i < n) {
      const double px = a.x + ux * o.rad->out;
      const double pz = a.z + uz * o.rad->out;
      prism(out, px, pz, o.rad->y0, o.rad->y1, 0.7, 4, stone, FIXED, 0.7, false);
      gothic::pinnacle(out, px, pz, o.rad->y1, 4, 0.6, shade(stone, 1.05));
      FlyerOpts fo;
      fo.drop = 2.8;
      fo.k = 3;
      flyingButtress(out, {px - ux * 0.5, o.rad->y1 - 0.6, pz - uz * 0.5}, {a.x + ux * 0.05, o.rad->to, a.z + uz * 0.05}, 0.55, shade(stone, 0.97), fo);
    }
  }
}

// gothic.ts:767 THE FLYERS of a straight bay row: at each z a pier at pierX from y0 to y1 with its pinnacle, and an arch up to (wallX, wallY).
struct FlyersOpts { std::optional<double> w, pin, drop; std::optional<int> tiers; };
inline void flyers(MeshBuilder& out, const std::vector<double>& zs, double pierX, double y0, double y1, double wallX, double wallY, const Rgb& stone,
                   const FlyersOpts& o = {}) {
  const double w = o.w ? *o.w : 0.9;
  const double s = jsSign(pierX - wallX);
  for (double z : zs) {
    prism(out, pierX, z, y0, y1, w * 0.72, 4, stone, FIXED, w * 0.72, false);
    prism(out, pierX, z, y1 - 0.4, y1, w * 0.86, 4, shade(stone, 1.05), FIXED, w * 0.86, false);
    gothic::pinnacle(out, pierX, z, y1, o.pin ? *o.pin : 4.5, w * 0.6, shade(stone, 1.05), o.tiers ? *o.tiers : 1);
    FlyerOpts fo;
    fo.drop = o.drop ? *o.drop : (y1 - y0) * 0.5;
    fo.k = 3;
    flyingButtress(out, {pierX - s * w * 0.5, y1 - 0.3, z}, {wallX + s * 0.05, wallY, z}, w * 0.6, shade(stone, 0.97), fo);
  }
}

// gothic.ts:781 A SPIRE: an `sides`-sided needle from (x, y0, z), radius r at the foot, `h` high; ribs, crockets, lucarnes, ball and cross.
struct SpireOpts { int sides = 8; std::optional<Rgb> rib; int lucarnes = 0; double lucarneAt = 0.14; double lucarneW = 1; std::optional<Rgb> cross; int crockets = 0; std::optional<Rgb> dark; };
inline void spire(MeshBuilder& out, double x, double z, double y0, double h, double r, const Rgb& c, const SpireOpts& o = {}) {
  const int n = o.sides;
  const double top = y0 + h;
  const double off = M_PI / n;
  auto at = [&](double i, double rr, double y) -> V3 {
    const double a = (i / n) * M_PI * 2 + off;
    return {x + jsSin(a) * rr, y, z + jsCos(a) * rr};
  };
  const double rt = std::max(0.03, r * 0.02);
  for (int i = 0; i < n; i++) {
    const double am = (((double)i + 0.5) / n) * M_PI * 2 + off;
    out.quad({{at(i, r, y0), at(i + 1, r, y0), at(i + 1, rt, top), at(i, rt, top)}}, {jsSin(am) * 0.97, r / h, jsCos(am) * 0.97}, UVQ, c, FIXED);
    if (o.rib) {
      const double a = ((double)i / n) * M_PI * 2 + off;
      const double ca = jsCos(a) * 0.09;
      const double sa = jsSin(a) * 0.09;
      const V3 p = at(i, r + 0.05, y0);
      const V3 q = at(i, rt + 0.03, top);
      out.quad({{V3{p[0] + ca, p[1], p[2] - sa}, V3{p[0] - ca, p[1], p[2] + sa}, V3{q[0] - ca * 0.3, q[1], q[2] + sa * 0.3}, V3{q[0] + ca * 0.3, q[1], q[2] - sa * 0.3}}},
               {jsSin(a), r / h, jsCos(a)}, UVQ, *o.rib, FIXED);
      for (int k = 1; k <= o.crockets; k++) {
        const double t = (double)k / (o.crockets + 1);
        const double cr = r + (rt - r) * t + 0.14;
        const double cy = y0 + h * t;
        const V3 pa = at(i, cr, cy);
        prism(out, pa[0], pa[2], cy - 0.2, cy + 0.2, 0.17, 4, *o.rib, FIXED, 0.02, false);
      }
    }
  }
  for (int k = 0; k < o.lucarnes; k++) {
    const double i = ((double)k * n) / (o.lucarnes ? o.lucarnes : 1);
    const double am = ((i + 0.5) / n) * M_PI * 2 + off;
    const double y = y0 + h * o.lucarneAt;
    const double rr = (r + (rt - r) * o.lucarneAt) * jsCos(M_PI / n);
    const double nx = jsSin(am);
    const double nz = jsCos(am);
    const double lw = r * 0.26 * o.lucarneW;
    const double lh = lw * 2.6;
    auto P = [&](double u, double v, double d) -> V3 { return {x + nx * (rr + d) + nz * u, y + v, z + nz * (rr + d) - nx * u}; };
    const Rgb col = o.rib ? *o.rib : shade(c, 1.2);
    out.quad({{P(-lw, 0, 0.45), P(lw, 0, 0.45), P(lw, lh * 0.6, 0.45), P(-lw, lh * 0.6, 0.45)}}, {nx, 0, nz}, UVQ, o.dark ? *o.dark : Rgb{0.05, 0.05, 0.06}, FIXED);
    out.quad({{P(-lw * 1.25, lh * 0.55, 0.5), P(lw * 1.25, lh * 0.55, 0.5), P(0, lh * 1.2, 0.5), P(0, lh * 1.2, 0.5)}}, {nx, 0, nz}, UVQ, col, FIXED);
    out.quad({{P(-lw, lh * 0.6, 0.45), P(0, lh * 1.2, 0.45), P(0, lh * 1.2, -0.3), P(-lw, lh * 0.2, -0.3)}}, {-nz * 0.7, 0.7, nx * 0.7}, UVQ, c, FIXED);
    out.quad({{P(0, lh * 1.2, 0.45), P(lw, lh * 0.6, 0.45), P(lw, lh * 0.2, -0.3), P(0, lh * 1.2, -0.3)}}, {nz * 0.7, 0.7, -nx * 0.7}, UVQ, c, FIXED);
  }
  if (o.cross) {
    const Rgb& cc = *o.cross;
    prism(out, x, z, top - 0.1, top + 0.16, 0.14, 6, cc, FIXED, 0.1, false);
    prism(out, x, z, top + 0.1, top + 1.5, 0.05, 4, cc, FIXED, 0.05, false);
    out.quad({{V3{x - 0.42, top + 1, z}, V3{x + 0.42, top + 1, z}, V3{x + 0.42, top + 1.1, z}, V3{x - 0.42, top + 1.1, z}}}, {0, 0, -1}, UVQ, cc, FIXED);
    out.quad({{V3{x + 0.42, top + 1, z}, V3{x - 0.42, top + 1, z}, V3{x - 0.42, top + 1.1, z}, V3{x + 0.42, top + 1.1, z}}}, {0, 0, 1}, UVQ, cc, FIXED);
  }
}

// gothic.ts:834 A BELFRY OPENING: an arched opening, dark behind, with its slate louvres across it and a stone net.
struct LouvredOpts { Head head = Head::pointed; int lights = 2; std::optional<int> slats; std::optional<Rgb> slate; std::optional<Tracery::Screen> screen; };
inline void louvred(const Frame& fr, double u, double y0, double w, double h, const Rgb& stone, const Rgb& dark, const LouvredOpts& o = {}) {
  Tracery t;
  t.stone = stone; t.glass = dark; t.head = o.head; t.lights = o.lights; t.far = true; t.screen = o.screen;
  traceryWindow(fr, u, y0, w, h, t);
  const double spring = springOf(y0, w, h, o.head);
  const int n = o.slats ? *o.slats : (int)std::max(3.0, jsRound((spring - y0) / 0.75));
  const Rgb c = o.slate ? *o.slate : Rgb{0.1, 0.11, 0.12};
  for (int i = 0; i < n; i++) rect(fr, u - w / 2 + 0.03, u + w / 2 - 0.03, y0 + ((spring - y0) * (i + 0.42)) / n, y0 + ((spring - y0) * (i + 0.72)) / n, 0.05, c);
}

// gothic.ts:843 A BLIND ARCADE: `n` round arches on colonnettes between u0 and u1, a shade back behind them, y0 to the crowns at y0 + h.
struct ArcadeOpts { double d = 0.14; Head head = Head::round; };
inline void blindArcade(const Frame& fr, double u0, double u1, double y0, double h, int n, const Rgb& stone, const Rgb& back, const ArcadeOpts& o = {}) {
  const double bay = (u1 - u0) / n;
  const double w = bay * 0.72;
  const double d = o.d;
  const Head head = o.head;
  const double spring = springOf(y0, w, h, head);
  for (int i = 0; i < n; i++) {
    const double u = u0 + bay * (i + 0.5);
    const auto edge = archEdge(u, spring, w, y0 + h - spring, head, 6);
    fillOpening(fr, u, y0, spring, edge, w, 0.02, back);
    for (size_t j = 0; j + 1 < edge.size(); j++) bar(fr, edge[j], edge[j + 1], 0.13, d, stone);
  }
  for (int i = 0; i <= n; i++) {
    const double u = u0 + bay * i;
    bar(fr, {u, y0}, {u, spring}, 0.2, d, stone);
    boxOn(fr, u - 0.17, u + 0.17, spring - 0.14, spring + 0.02, 0, d + 0.04, shade(stone, 1.05));
  }
  boxOn(fr, u0 - 0.05, u1 + 0.05, y0 - 0.22, y0, 0, d + 0.06, shade(stone, 1.03));
}

// gothic.ts:863
enum class Order { doric, ionic, corinthian };

// gothic.ts:868 AN ENGAGED COLUMN on the wall at u, y0 to y1, radius r: the half-drum in 5 faces (3 far), its base, and its order's capital.
inline void engaged(const Frame& fr, double u, double y0, double y1, double r, const Rgb& stone, Order order = Order::corinthian, bool far = false) {
  const int sides = far ? 3 : 5;
  auto pt = [&](double i, double rr, double y) -> V3 {
    const double a = (i / sides) * M_PI;
    return fr.P(u - jsCos(a) * rr, y, jsSin(a) * rr);
  };
  const double capH = order == Order::doric ? r * 0.9 : order == Order::ionic ? r * 1.1 : r * 2.1;
  const double baseH = r * 0.9;
  for (int i = 0; i < sides; i++) {
    const double am = (((double)i + 0.5) / sides) * M_PI;
    const double nu = -jsCos(am);
    const double nd = jsSin(am);
    const V3 nn{fr.t[0] * nu + fr.n[0] * nd, 0, fr.t[2] * nu + fr.n[2] * nd};
    const Rgb col = shade(stone, 0.86 + nd * 0.18);
    fr.out->quad({{pt(i, r, y0 + baseH), pt(i + 1, r, y0 + baseH), pt(i + 1, r * 0.92, y1 - capH), pt(i, r * 0.92, y1 - capH)}}, nn, UVQ, col, FIXED);
    if (!far && order != Order::ionic) {
      // the bell
      fr.out->quad({{pt(i, r * 0.92, y1 - capH), pt(i + 1, r * 0.92, y1 - capH), pt(i + 1, r * 1.28, y1 - r * 0.28), pt(i, r * 1.28, y1 - r * 0.28)}}, nn, UVQ, shade(col, 1.06), FIXED);
    }
  }
  const double hw = r * 1.32;
  boxOn(fr, u - hw, u + hw, y0, y0 + baseH, 0, hw, shade(stone, 1.02));
  boxOn(fr, u - hw * 1.02, u + hw * 1.02, y1 - r * 0.28, y1, 0, hw * 1.02, shade(stone, 1.05));
  if (order == Order::ionic)
    for (double s : {-1.0, 1.0}) boxOn(fr, u + s * r * 0.9 - r * 0.38, u + s * r * 0.9 + r * 0.38, y1 - capH, y1 - r * 0.28, 0, r + 0.1, shade(stone, 1.08));
  if (order == Order::doric && !far) boxOn(fr, u - hw * 0.84, u + hw * 0.84, y1 - capH, y1 - r * 0.28, 0, hw * 0.84, shade(stone, 1.02));
}

// gothic.ts:898 AN ENTABLATURE across a front at y: architrave, frieze and cornice in three steps with the cornice's soffit, `h` in all.
inline void entablature(const Frame& fr, double u0, double u1, double y, double h, double d, const Rgb& stone, const std::optional<Rgb>& frieze = std::nullopt) {
  const double a = h * 0.36;
  const double f = h * 0.3;
  boxOn(fr, u0, u1, y, y + a, 0, d, shade(stone, 1.02), true);
  rect(fr, u0, u1, y + a, y + a + f, d - 0.05, frieze ? *frieze : shade(stone, 0.96));
  boxOn(fr, u0 - 0.15, u1 + 0.15, y + a + f, y + h, 0, d + 0.36, shade(stone, 1.06), true);
}

// gothic.ts:954 A SCROLL joining an upper storey to a lower (the Baroque volute): a band on a quarter curve, a coil at its foot and at its head.
inline void volute(const Frame& fr, double uFoot, double yFoot, double uHead, double yHead, double d, const Rgb& stone) {
  const int k = 6;
  std::vector<UP> pts;
  for (int i = 0; i <= k; i++) {
    const double t = (double)i / k;
    // a concave sweep, flattest at the foot and steepest at the head
    pts.push_back({uFoot + (uHead - uFoot) * jsSin((t * M_PI) / 2), yFoot + (yHead - yFoot) * (1 - jsCos((t * M_PI) / 2))});
  }
  const Rgb c = shade(stone, 1.03);
  for (int i = 0; i < k; i++) {
    // filled from the curve down to the storey's foot: the scroll's web, against the upper wall
    fr.out->quad({{fr.P(pts[i][0], yFoot, d * 0.7), fr.P(pts[i + 1][0], yFoot, d * 0.7), fr.P(pts[i + 1][0], pts[i + 1][1], d * 0.7), fr.P(pts[i][0], pts[i][1], d * 0.7)}}, fr.n, UVQ, stone, FIXED);
    rib(fr, pts[i], pts[i + 1], std::fabs(yHead - yFoot) * 0.08 + 0.16, 0, d, c);
  }
  const double coils[2][3] = {{uFoot, yFoot + 0.38, 0.42}, {uHead, yHead, 0.34}};
  for (const auto& cl : coils) {
    const double u = cl[0], y = cl[1], r = cl[2];
    std::vector<UP> q;
    for (int i = 0; i <= 8; i++) q.push_back({u + jsCos(((double)i / 8) * M_PI * 2) * r, y + jsSin(((double)i / 8) * M_PI * 2) * r});
    for (int i = 0; i < 8; i += 2)
      fr.out->quad({{fr.P(u, y, d + 0.08), fr.P(q[i][0], q[i][1], d + 0.08), fr.P(q[i + 1][0], q[i + 1][1], d + 0.08), fr.P(q[i + 2][0], q[i + 2][1], d + 0.08)}}, fr.n, UVQ, shade(c, 1.05), FIXED);
    for (int i = 0; i < 8; i += 2) {
      bar(fr, q[i], q[i + 2], 0.07, d + 0.1, shade(stone, 0.7));
    }
  }
}

}  // namespace gothic
}  // namespace geo
