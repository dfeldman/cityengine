// landmarks/facade.ts — facade(): a building said in SLOTS (ground / shaft / top / bands / crown / frame / entrance), WHOLE FILE, plus bankTemple().
// Line-by-line; `// facade.ts:N`. Naming: facade.ts's `Frame` interface is gothic.hpp's struct, so it is `FacadeFrame` here; `Face` is TowerFace
// (see tower.hpp). Materials are their TS names ('limestone', 'dark-brick' ...), a null material is "". Include as "landmarks/facade.hpp":
// a bare "facade.hpp" is the city's facade of runtime/geo.
#pragma once
#include <stdexcept>
#include "kit.hpp"
#include "parts.hpp"
#include "tower.hpp"
#include "column.hpp"

namespace geo {

using Order = ColumnOrder;  // facade.ts:43
using Material = std::string;  // facade.ts:61 'granite' | 'limestone' ... ; "" = null
using Windows = std::string;   // facade.ts:135

// facade.ts:54 — 'front' | 'street' | 'all' | an edge index
struct On { enum K { front, street, all, num } k = front; int idx = 0; };

// facade.ts:95
struct Ground {
  std::string kind;  // arcade colonnade giant-order portico shopfronts rusticated recessed plain
  double arches = 0, columns = 0, storeys = 0, depth = 0, steps = 0, bays = 0;
  Material material;
  std::optional<On> on;
  std::optional<Order> order;
  Windows windows;
  bool engaged = false, flanks = false, pediment = false, projecting = false;
};
// facade.ts:140
struct ShaftBy { On on; Windows windows; Material material; };
struct Shaft { double storeys = 0; Windows windows; Material material; std::vector<ShaftBy> by; };
// facade.ts:156
struct Top { std::string kind; double storeys = 0, by = 0; Material material; };  // glazed attic arcaded setback
// facade.ts:167 — "" is null
struct Bands { std::string aboveGround, belowTop, top; };
// facade.ts:186
struct FrameVerticals { std::string kind, at; double width = 0; std::optional<Order> order; std::optional<double> count; };  // kind pier column pilaster quoins; at corners | bays
struct FrameHorizontals { double top = 0, base = 0; };
struct FacadeFrame { std::optional<FrameVerticals> verticals; std::optional<FrameHorizontals> horizontals; double recess = 0; Material material; };
// facade.ts:197
struct Stoop { double height = 0; std::optional<double> splay; StairRail rail; std::optional<double> width; };
struct Entrance { std::string at = "centre"; int atIdx = 0; std::string kind; double steps = 0; std::optional<Stoop> stoop; };  // at: centre | corner | (number: atIdx)
// facade.ts:223
struct FacadeSpec {
  std::optional<Ground> ground;
  std::optional<Shaft> shaft;
  std::optional<Top> top;
  std::optional<Bands> bands;
  std::optional<Crown> crown;
  std::optional<FacadeFrame> frame;
  std::optional<Entrance> entrance;
  Material material;
};

namespace facade_ts {

struct MatRow { Rgb wall; const char* surface; std::optional<Rgb> glass; };
// facade.ts:65
inline const MatRow& MATERIALS(const std::string& m) {
  static const std::vector<std::pair<std::string, MatRow>> T = {
    {"granite", {{0.56, 0.56, 0.58}, "granite", std::nullopt}},
    {"limestone", {{0.84, 0.82, 0.75}, "ashlar", std::nullopt}},
    {"marble", {{0.92, 0.91, 0.87}, "ashlar", std::nullopt}},
    {"sandstone", {{0.78, 0.68, 0.54}, "ashlar", std::nullopt}},
    {"terracotta", {{0.88, 0.85, 0.76}, "terracotta", std::nullopt}},
    {"brick", {{0.47, 0.23, 0.18}, "brick", std::nullopt}},
    {"dark-brick", {{0.36, 0.22, 0.2}, "brick", std::nullopt}},
    {"dark-stone", {{0.3, 0.3, 0.32}, "granite", std::nullopt}},
    {"concrete", {{0.72, 0.72, 0.7}, "concrete", std::nullopt}},
    {"precast", {{0.82, 0.81, 0.78}, "concrete", std::nullopt}},
    {"stucco", {{0.88, 0.86, 0.8}, "stucco", std::nullopt}},
    {"bronze", {{0.26, 0.24, 0.2}, "metal", std::nullopt}},
    {"glass", {{0.33, 0.35, 0.39}, "metal", Rgb{0.34, 0.45, 0.5}}},
  };
  for (const auto& t : T) if (t.first == m) return t.second;
  throw std::runtime_error("facade(): unknown material " + m);
}

inline const Rgb DARK_GLASS = {0.17, 0.19, 0.22};  // facade.ts:83

// facade.ts:237 — `windows: 'wide'` means `solid: 0.25`. The model reports what it SEES; the kit converts.
inline TowerFace faceFor(const Windows& w, const Material& m, double storeyH) {
  const MatRow& mat = MATERIALS(m);
  TowerFace f;
  f.wall = mat.wall; f.glass = mat.glass ? *mat.glass : DARK_GLASS; f.floor = storeyH; f.material = mat.surface;
  if (w == "wide") { f.kind = FaceKind::punched; f.pitch = 4.2; f.solid = 0.25; }
  else if (w == "balanced") { f.kind = FaceKind::punched; f.pitch = 3; f.solid = 0.45; }
  else if (w == "small") { f.kind = FaceKind::punched; f.pitch = 2.6; f.solid = 0.62; }
  else if (w == "arched") { f.kind = FaceKind::punched; f.pitch = 3; f.solid = 0.5; f.arched = true; }
  else if (w == "continuous") { f.kind = FaceKind::curtain; f.pitch = 1.6; }
  else if (w == "vertical") { f.kind = FaceKind::fins; f.pitch = 2.4; f.solid = 0.4; f.depth = 0.45; }
  else if (w == "horizontal") { f.kind = FaceKind::bands; f.pitch = 3; f.solid = 0.42; }
  else if (w == "bays") { f.kind = FaceKind::bays; f.pitch = 3; f.solid = 0.5; f.bay = TowerFace::Bay{0.9, false}; }
  else if (w == "dressed") { f.kind = FaceKind::punched; f.pitch = 3.6; f.solid = 0.5; f.head = "architrave"; }
  else if (w == "pedimented") { f.kind = FaceKind::punched; f.pitch = 3.8; f.solid = 0.52; f.head = "pediment"; }
  else if (w == "segmental") { f.kind = FaceKind::punched; f.pitch = 3.8; f.solid = 0.52; f.head = "segmental"; }
  return f;
}

// facade.ts:257 — The wall a ground treatment stands on or in: what the tower draws over those storeys.
inline TowerFace groundFace(const Ground& g, const Material& m, double storeyH, double frontL) {
  const MatRow& mat = MATERIALS(m);
  TowerFace f;
  if (g.kind == "arcade" || g.kind == "colonnade" || g.kind == "portico") {
    f.kind = FaceKind::blank; f.wall = mat.wall; f.floor = storeyH; f.material = mat.surface;
  } else if (g.kind == "giant-order") {
    return faceFor(g.windows, m, storeyH);
  } else if (g.kind == "shopfronts") {
    f.kind = FaceKind::fins; f.wall = mat.wall; f.glass = mat.glass ? *mat.glass : DARK_GLASS; f.floor = storeyH;
    f.pitch = frontL / jsMax(1, g.bays); f.solid = 0.26; f.depth = 0.25; f.material = mat.surface;
  } else if (g.kind == "rusticated") {
    f.kind = FaceKind::punched; f.wall = mat.wall; f.glass = DARK_GLASS; f.floor = storeyH; f.pitch = 3.2; f.solid = 0.66; f.material = "ashlar";
  } else {  // recessed, plain
    f.kind = FaceKind::punched; f.wall = mat.wall; f.glass = mat.glass ? *mat.glass : DARK_GLASS; f.floor = storeyH; f.pitch = 3.2; f.solid = 0.5; f.material = mat.surface;
  }
  return f;
}

// facade.ts:275
inline TowerFace topFace(const Top& t, const Material& m, double storeyH) {
  const MatRow& mat = MATERIALS(m);
  if (t.kind == "glazed") {
    TowerFace f; f.kind = FaceKind::curtain; f.wall = mat.wall; f.glass = mat.glass ? *mat.glass : Rgb{0.3, 0.4, 0.46}; f.floor = storeyH; f.pitch = 2; f.material = "metal";
    return f;
  }
  if (t.kind == "arcaded") return faceFor("arched", m, storeyH);
  if (t.kind == "attic") { TowerFace f = faceFor("small", m, storeyH); f.floor = storeyH; return f; }
  return faceFor("balanced", m, storeyH);  // setback
}

// facade.ts:288 — The edges of `ring` a slot's `on` selects.
inline std::vector<int> edgesFor(const Ring& ring, const On& on = On{}) {
  const int n = (int)ring.size();
  if (on.k == On::num) return {((on.idx % n) + n) % n};
  const int front = longestEdge(ring);
  if (on.k == On::front) return {front};
  std::vector<int> all;
  for (int i = 0; i < n; i++) all.push_back(i);
  if (on.k == On::all) return all;
  const double L = edgeAt(ring, front).L;
  std::vector<int> o;
  for (int i : all) if (edgeAt(ring, i).L >= L * 0.75) o.push_back(i);
  return o;
}

struct Corner { P2 at; double heading; };
// facade.ts:300 — The ring's SHARP corners — a turn of more than `deg` degrees, so a rounded plan is not all corners.
inline std::vector<Corner> sharpCorners(const Ring& ring, double deg = 30) {
  std::vector<Corner> out;
  const int n = (int)ring.size();
  for (int i = 0; i < n; i++) {
    const EdgeAt prev = edgeAt(ring, (i - 1 + n) % n);
    const EdgeAt next = edgeAt(ring, i);
    double d = std::fabs(jsAtan2(next.tz, next.tx) - jsAtan2(prev.tz, prev.tx));
    if (d > M_PI) d = M_PI * 2 - d;
    if (d > (deg * M_PI) / 180) out.push_back({ring[i], (prev.heading + next.heading) / 2});
  }
  return out;
}

// facade.ts:313 — A ledge standing `depth` proud of the ring between y0 and y1: a cornice, a string course, a frame band.
inline void ledge(MeshBuilder& out, const Ring& ring, double y0, double y1, double depth, const Rgb& c, const std::string& surface) {
  const Ring outer = insetRing(ring, -depth);
  TowerFace bf; bf.kind = FaceKind::blank; bf.wall = c; bf.material = surface;
  faceBand(out, outer, y0, y1, bf);
  const double tag = surfaceTag(surface);
  for (size_t i = 0; i < ring.size(); i++) {
    const size_t j = (i + 1) % ring.size();
    out.quad({{{ring[i].x, y1, ring[i].z}, {ring[j].x, y1, ring[j].z}, {outer[j].x, y1, outer[j].z}, {outer[i].x, y1, outer[i].z}}}, {0, 1, 0}, UVQ, c, tag);
    out.quad({{{outer[i].x, y0, outer[i].z}, {outer[j].x, y0, outer[j].z}, {ring[j].x, y0, ring[j].z}, {ring[i].x, y0, ring[i].z}}}, {0, -1, 0}, UVQ, c, tag);
  }
}

// facade.ts:326 — The underside of an overhang: a downward ring between an inner and an outer outline at y.
inline void soffit(MeshBuilder& out, const Ring& inner, const Ring& outer, double y, const Rgb& c) {
  for (size_t i = 0; i < inner.size(); i++) {
    const size_t j = (i + 1) % inner.size();
    out.quad({{{outer[i].x, y, outer[i].z}, {outer[j].x, y, outer[j].z}, {inner[j].x, y, inner[j].z}, {inner[i].x, y, inner[i].z}}}, {0, -1, 0}, UVQ, c, 0);
  }
}

// facade.ts:332 — A flight of `n` treads in front of an edge, centred on `u` along it, `w` metres wide.
inline void steps(MeshBuilder& out, const EdgeAt& e, double u, double w, double n, const Rgb& c, const std::string& surface) {
  const double tread = 0.34;
  const double rise = 0.16;
  const double tag = surfaceTag(surface);
  for (int k = 0; k < n; k++) {
    const double o = (n - k) * tread;
    const double cx = e.a.x + e.tx * u + e.nx * (o - tread / 2);
    const double cz = e.a.z + e.tz * u + e.nz * (o - tread / 2);
    boxAlong(out, cx, (k + 0.5) * rise * 0.5, cz, w / 2 + (n - k) * 0.12, (k + 1) * rise / 2, tread / 2, e.heading, c, tag);
  }
}

// facade.ts:347 — the slots that draw parts
inline void drawGround(MeshBuilder& out, const Ring& ring, const Ground& g, double h, const Material& wallMat) {
  const Material m = !g.material.empty() ? g.material : wallMat;
  const MatRow& mat = MATERIALS(m);
  if (g.kind == "arcade") {  // facade.ts:349 (the long BUGS.md #96 note on `on` defaulting to 'all' is in the TS)
    const double minBay = 1.6;
    for (int i : edgesFor(ring, g.on ? *g.on : On{On::all, 0})) {
      const EdgeAt e = edgeAt(ring, i);
      if (e.L < minBay) continue;
      const double n = jsMax(1, jsMin(g.arches, std::floor(e.L / minBay)));
      ArcadeOpts ao;
      ao.colour = mat.wall; ao.material = mat.surface; ao.order = g.order;
      if (g.order) ao.tier = ColumnTier::near;
      ao.depth = jsMin(1.1, h * 0.16); ao.piers = !g.order;
      arcade(out, e.a, e.b, 0, h * 0.94, n, ao);
    }
    return;
  }
  if (g.kind == "giant-order") {  // facade.ts:381
    for (int i : edgesFor(ring, g.on ? *g.on : On{})) {
      const EdgeAt e = edgeAt(ring, i);
      const double flank = g.flanks ? jsMin(0.2, (e.L / jsMax(2, g.columns)) * 0.55 / jsMax(6, e.L)) : 0;
      const double t0 = flank;
      const double t1 = 1 - flank;
      const P2 A = {e.a.x + e.tx * e.L * t0, e.a.z + e.tz * e.L * t0};
      const P2 B = {e.a.x + e.tx * e.L * t1, e.a.z + e.tz * e.L * t1};
      const double run = jsHypot({B.x - A.x, B.z - A.z});
      const double ent = jsMax(1.2, h * 0.11);
      const double colH = h - ent - 0.4;
      const double r = jsMax(0.42, colH * 0.05 + 0.24);
      const double o = g.engaged ? r * 0.55 : jsMax(1.3, h * 0.07);
      ColonnadeOpts co;
      co.radius = r; co.out = o; co.colour = mat.wall; co.material = mat.surface; co.order = g.order;
      co.tier = colH >= 10 ? ColumnTier::near : ColumnTier::mid; co.entablature = ent; co.frieze = friezeFor(g.order);
      colonnade(out, A, B, 0, colH, jsMax(2, g.columns), co);
      if (g.flanks) {
        const double ts[2] = {t0, t1};
        for (double t : ts) {
          const double bw = e.L * flank;
          const double u = t == t0 ? bw / 2 : e.L - bw / 2;
          const double d = (o + r) / 2 + 0.1;
          boxAlong(out, e.a.x + e.tx * u + e.nx * (d / 2), h / 2, e.a.z + e.tz * u + e.nz * (d / 2),
                   bw / 2, h / 2, d / 2 + 0.05, e.heading, mat.wall, surfaceTag(mat.surface));
        }
      }
      if (g.pediment) {
        MeshBuilder part;
        const double w = run / 2 + o;
        pediment(part, -w, w, -o - 0.5, colH + ent + 0.2, w * 0.3, o * 0.9, mat.wall);
        placed(out, part, e.heading + M_PI, (A.x + B.x) / 2, (A.z + B.z) / 2);
      }
    }
    return;
  }
  if (g.kind == "colonnade" || g.kind == "portico") {  // facade.ts:430
    const double n = g.columns;
    for (int i : edgesFor(ring, g.on ? *g.on : On{})) {
      const EdgeAt e = edgeAt(ring, i);
      const bool projecting = g.kind == "portico" ? g.projecting : false;
      const double o = projecting ? jsMax(1.8, h * 0.18) : jsMax(1.4, h * 0.16);
      const double t0 = g.kind == "portico" ? 0.5 - jsMin(0.45, (n * 0.09)) : 0;
      const double t1 = g.kind == "portico" ? 0.5 + jsMin(0.45, (n * 0.09)) : 1;
      const P2 A = {e.a.x + e.tx * e.L * t0, e.a.z + e.tz * e.L * t0};
      const P2 B = {e.a.x + e.tx * e.L * t1, e.a.z + e.tz * e.L * t1};
      const double stepH = g.kind == "portico" ? g.steps * 0.16 : 0;
      const double colH = h * 0.86 - stepH;
      ColonnadeOpts co;
      co.radius = jsMax(0.4, colH * 0.055 + 0.28); co.out = o; co.colour = mat.wall; co.material = mat.surface;
      co.order = g.order; co.tier = colH >= 7 ? ColumnTier::near : ColumnTier::mid; co.entablature = jsMax(1, h * 0.12);
      co.frieze = friezeFor(g.order);
      colonnade(out, A, B, stepH, colH, jsMax(2, n), co);
      if (g.kind == "portico") {
        if (g.steps > 0) steps(out, e, e.L * (t0 + t1) / 2, jsHypot({B.x - A.x, B.z - A.z}) + o, g.steps, mat.wall, mat.surface);
        if (g.pediment) {
          MeshBuilder part;
          const double w = jsHypot({B.x - A.x, B.z - A.z}) / 2 + 0.6;
          const double y = stepH + colH + jsMax(1, h * 0.12) + 0.2;
          pediment(part, -w, w, -o - 0.4, y, w * 0.34, o * 0.9, mat.wall);
          placed(out, part, e.heading + M_PI, (A.x + B.x) / 2, (A.z + B.z) / 2);
        }
      }
    }
  }
}

// facade.ts:481
inline void drawFrame(MeshBuilder& out, const Ring& ring, const FacadeFrame& f, double H, double groundTop) {
  const MatRow& mat = MATERIALS(f.material);
  const double tag = surfaceTag(mat.surface);
  if (f.verticals) {
    const FrameVerticals& v = *f.verticals;
    const double d = jsMax(f.recess + 0.15, v.width * 0.7);
    auto put = [&](const P2& at, double heading) {
      if (v.kind == "quoins") { quoins(out, at, heading, 0, H, mat.wall, mat.surface); return; }
      if (v.kind == "column" || v.kind == "pilaster") {
        const double r = v.width / 2;
        const double x = at.x + (v.kind == "pilaster" ? 0 : jsSin(heading) * r * 0.6);
        const double z = at.z + (v.kind == "pilaster" ? 0 : jsCos(heading) * r * 0.6);
        ColumnOpts co; co.order = v.order ? *v.order : ColumnOrder::doric; co.tier = H >= 12 ? ColumnTier::near : ColumnTier::mid; co.tag = tag; co.heading = heading;
        classicalColumn(out, x, z, 0, H, r, mat.wall, co);
        if (v.kind == "pilaster") boxAlong(out, at.x, H / 2, at.z, v.width / 2, H / 2, d * 0.35, heading, mat.wall, tag);
      } else {
        boxAlong(out, at.x, H / 2, at.z, v.width / 2, H / 2, d, heading, mat.wall, tag);
      }
    };
    if (v.at == "corners" || v.kind == "quoins") {
      for (const Corner& c : sharpCorners(ring)) put(c.at, c.heading);
    } else {
      for (int i : edgesFor(ring, On{On::street, 0})) {
        const EdgeAt e = edgeAt(ring, i);
        const double n = jsMax(2, v.count ? *v.count : jsRound(e.L / 6));
        for (int k = 0; k <= n; k++) {
          const double u = (k / n) * e.L;
          put({e.a.x + e.tx * u, e.a.z + e.tz * u}, e.heading);
        }
      }
    }
  }
  if (f.horizontals) {
    if (f.horizontals->base > 0) ledge(out, ring, 0, jsMax(0.8, groundTop * 0.35), f.horizontals->base, mat.wall, mat.surface);
    if (f.horizontals->top > 0) ledge(out, ring, H - jsMax(1.2, H * 0.06), H, f.horizontals->top, mat.wall, mat.surface);
  }
}

// facade.ts:515
inline void drawEntrance(MeshBuilder& out, const Ring& ring, const Entrance& en, double storeyH, const Material& m) {
  const MatRow& mat = MATERIALS(m);
  const int n = (int)ring.size();
  const int i = en.at == "num" ? ((en.atIdx % n) + n) % n : longestEdge(ring);
  const EdgeAt e = edgeAt(ring, i);
  const double u = en.at == "corner" ? e.L * 0.14 : e.L * 0.5;
  const double h = en.kind == "portal" ? jsMin(storeyH * 1.5, 7) : jsMin(storeyH * 0.82, 4.2);
  const double w = en.kind == "portal" ? 3.6 : 2.6;
  const double y0 = en.stoop ? en.stoop->height : en.steps * 0.16;
  const Rgb dark = {0.1, 0.1, 0.12};
  const double px = e.a.x + e.tx * u;
  const double pz = e.a.z + e.tz * u;
  const double inset = en.kind == "recessed" ? 0.9 : 0.12;
  boxAlong(out, px - e.nx * inset * 0.5, y0 + h / 2, pz - e.nz * inset * 0.5, w / 2, h / 2, inset, e.heading, dark, 0);
  const double t = en.kind == "portal" ? 0.55 : 0.3;
  for (double s : {-1.0, 1.0}) {
    boxAlong(out, px + e.tx * s * (w / 2 + t / 2) + e.nx * 0.12, y0 + h / 2, pz + e.tz * s * (w / 2 + t / 2) + e.nz * 0.12,
             t / 2, h / 2 + t / 2, 0.22, e.heading, mat.wall, surfaceTag(mat.surface));
  }
  boxAlong(out, px + e.nx * 0.14, y0 + h + t / 2, pz + e.nz * 0.14, w / 2 + t, t / 2 + 0.1, 0.28, e.heading, mat.wall, surfaceTag(mat.surface));
  if (en.stoop) {
    const double fw = jsMax(w + 1.2, en.stoop->width ? *en.stoop->width : w + 1.2);
    const double from = jsMax(0, (u - fw / 2) / e.L);
    const double to = jsMin(1, (u + fw / 2) / e.L);
    StairOpts so;
    so.from = from; so.to = to; so.anchor = "top"; so.splay = en.stoop->splay ? *en.stoop->splay : 0;
    so.rail = !en.stoop->rail.empty() ? en.stoop->rail : "none"; so.colour = mat.wall; so.material = mat.surface;
    stair(out, e.a, e.b, 0, en.stoop->height, so);
  } else if (en.steps > 0) steps(out, e, u, w + 1.2, en.steps, mat.wall, mat.surface);
}

}  // namespace facade_ts

using facade_ts::edgesFor;

// facade.ts:86,88
inline Rgb materialColour(const Material& m) { return facade_ts::MATERIALS(m).wall; }
inline std::string materialSurface(const Material& m) { return facade_ts::MATERIALS(m).surface; }

// facade.ts:584 — Raise a building from its fitted footprint, said in slots. Throws when ground, shaft and top are all null.
inline void facade(MeshBuilder& out, const Fit& fit, const FacadeSpec& spec) {
  using namespace facade_ts;
  const Ring ring = towerRing(fit);
  const double H = fit.height > 3 ? fit.height : 12;
  const double gS = spec.ground ? spec.ground->storeys : 0;
  const double sS = spec.shaft ? spec.shaft->storeys : 0;
  const double tS = spec.top ? spec.top->storeys : 0;
  const double total = gS + sS + tS;
  if (total <= 0) throw std::runtime_error("facade(): ground, shaft and top are all null (or zero storeys) — a building is at least one of them");
  const double storeyH = H / total;
  const double groundTop = (gS / total) * H;
  const double recess = jsMax(spec.frame ? spec.frame->recess : 0, 0);

  std::vector<Tier> tiers;
  double cum = 0;
  const std::optional<double> firstInset = recess > 0 ? std::optional<double>(recess) : std::nullopt;

  if (spec.ground) {
    cum += gS;
    const Ground& g = *spec.ground;
    const Material gm = !g.material.empty() ? g.material : spec.material;
    Tier t;
    t.to = cum / total;
    t.face = groundFace(g, gm, storeyH, edgeAt(ring, longestEdge(ring)).L);
    t.inset = g.kind == "recessed" ? std::optional<double>(g.depth + recess) : firstInset;
    tiers.push_back(t);
  }
  if (spec.shaft) {
    cum += sS;
    const Shaft& sh = *spec.shaft;
    std::optional<double> back;
    if (spec.ground && spec.ground->kind == "recessed") back = -spec.ground->depth;
    Tier t;
    for (const ShaftBy& o : sh.by) {
      FaceOverride ov; ov.edges = edgesFor(ring, o.on); ov.face = faceFor(o.windows, !o.material.empty() ? o.material : spec.material, storeyH);
      t.faceOverrides.push_back(ov);
    }
    t.to = cum / total;
    t.face = faceFor(sh.windows, !sh.material.empty() ? sh.material : spec.material, storeyH);
    t.inset = back ? back : (tiers.empty() ? firstInset : std::nullopt);
    tiers.push_back(t);
  }
  if (spec.top) {
    cum += tS;
    std::optional<double> back;
    if (!spec.shaft && spec.ground && spec.ground->kind == "recessed") back = -spec.ground->depth;
    Tier t;
    t.to = cum / total;
    t.face = topFace(*spec.top, !spec.top->material.empty() ? spec.top->material : spec.material, storeyH);
    t.inset = spec.top->kind == "setback" ? std::optional<double>(spec.top->by) : (back ? back : (tiers.empty() ? firstInset : std::nullopt));
    tiers.push_back(t);
  }

  const MatRow& wallMat = MATERIALS(spec.material);
  std::vector<CornicePlace> cornices;
  if (spec.bands) {
    const double belowTopAt = (gS + sS) / total;
    if (!spec.bands->aboveGround.empty() && gS > 0 && sS + tS > 0) {
      const bool str = spec.bands->aboveGround == "string";
      cornices.push_back({jsMin(1.49, gS / total), str ? 0.25 : 0.6, str ? 0.4 : 0.8, wallMat.wall});
    }
    if (!spec.bands->belowTop.empty() && tS > 0 && gS + sS > 0) {
      const bool str = spec.bands->belowTop == "string";
      cornices.push_back({jsMin(1.49, belowTopAt), str ? 0.25 : 0.6, str ? 0.4 : 0.8, wallMat.wall});
    }
    if (!spec.bands->top.empty()) {
      const bool deep = spec.bands->top == "bracketed" || spec.bands->top == "modillion";
      cornices.push_back({0.999, deep ? 1.3 : 0.7, deep ? 1.4 : 0.8, wallMat.wall});
    }
  }

  TowerSpec ts;
  ts.height = H; ts.tiers = tiers; ts.cornices = cornices; ts.roof = Rgb{0.42, 0.42, 0.44}; ts.crown = spec.crown;
  tower(out, fit, ts);

  if (spec.bands && (spec.bands->top == "dentil" || spec.bands->top == "modillion")) {  // facade.ts:690
    const bool deep = spec.bands->top == "modillion";
    const double cH = deep ? 1.4 : 0.8;
    const double cD = deep ? 1.3 : 0.7;
    const double art = deep ? 1.9 : 1.5;
    const double at = H - cH - (deep ? 0.34 : 0.2);
    dentilCourse(out, recess > 0 ? insetRing(ring, recess) : ring, at - art * (deep ? 0.7 : 0.74),
                 art, cD * 0.78, wallMat.wall, wallMat.surface, deep ? "modillion" : "dentil");
  }

  if (spec.ground && spec.ground->kind == "recessed" && (sS > 0 || tS > 0)) {  // facade.ts:712
    const Ring outer = recess > 0 ? insetRing(ring, recess) : ring;
    soffit(out, insetRing(outer, spec.ground->depth), outer, groundTop, wallMat.wall);
  }

  const Ring wallRing = recess > 0 ? insetRing(ring, recess) : ring;
  if (spec.ground) drawGround(out, spec.ground->kind == "recessed" ? insetRing(wallRing, spec.ground->depth) : wallRing, *spec.ground, groundTop, spec.material);
  if (spec.frame) drawFrame(out, ring, *spec.frame, H, groundTop);
  if (spec.entrance) drawEntrance(out, wallRing, *spec.entrance, storeyH, spec.material);
}

// facade.ts:741 — bankTemple(): the neoclassical bank-and-civic-temple vocabulary as one call.
struct Esplanade { double height = 0; std::optional<double> splay; };
struct DomeSpec { double height = 0; std::optional<double> radius; Rgb colour{}; std::optional<double> drum; };
struct BankTempleSpec {
  double columns = 0; Order order = Order::tuscan; double storeys = 0; Windows windows;
  bool engaged = false, flanks = false, pediment = false;
  Material material;
  std::optional<Top> top;
  Bands bands;
  std::optional<Esplanade> esplanade;
  std::optional<DomeSpec> dome;
  std::optional<On> on;
};
inline void bankTemple(MeshBuilder& out, const Fit& fit, const BankTempleSpec& spec) {
  FacadeSpec fs;
  Ground g; g.kind = "giant-order"; g.columns = spec.columns; g.storeys = spec.storeys; g.order = spec.order; g.windows = spec.windows;
  g.engaged = spec.engaged; g.flanks = spec.flanks; g.pediment = spec.pediment; g.material = spec.material; g.on = spec.on;
  fs.ground = g;
  fs.top = spec.top;
  fs.bands = spec.bands;
  if (spec.dome) {
    Crown c; c.kind = "dome"; c.height = spec.dome->height; c.radius = spec.dome->radius; c.colour = spec.dome->colour; c.drum = spec.dome->drum;
    fs.crown = c;
  }
  Entrance en; en.at = "centre"; en.kind = "portal"; en.steps = spec.esplanade ? 0 : 3;
  fs.entrance = en;
  fs.material = spec.material;
  facade(out, fit, fs);
  if (spec.esplanade) {
    const Ring ring = towerRing(fit);
    const int i = spec.on && spec.on->k == On::num ? spec.on->idx : longestEdge(ring);
    const EdgeAt e = edgeAt(ring, i);
    StairOpts so;
    so.preset = "esplanade"; so.splay = spec.esplanade->splay ? *spec.esplanade->splay : 0.12; so.colour = materialColour(spec.material); so.anchor = "top";
    stair(out, e.a, e.b, 0, jsMax(0.3, spec.esplanade->height), so);
  }
}

}  // namespace geo
