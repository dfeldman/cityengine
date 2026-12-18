// lmT15: the Paris termini, landmarks/paris/stations/{bercy,gare-du-nord,gare-de-lyon,austerlitz,gare-de-lest,saint-lazare}.ts,
// line-by-line on the kit in paris_stations_kit.hpp. `// file.ts:N` tags. engraved() is a real sign() (stations kit); out.grounds is a documented no-op.
#pragma once
#include <algorithm>
#include <array>
#include <cmath>
#include <vector>
#include "signage.hpp"
#include "paris_stations_kit.hpp"

namespace geo {
namespace stations_ts {

inline const PartRow& partById(const Parts& P, std::initializer_list<const char*> keys, const std::string& id) {
  for (const char* k : keys) for (const PartRow& p : P.at(k)) if (p.id == id) return p;
  throw std::runtime_error("no part " + id);
}
inline std::vector<double> xsOf(const Ring& r) { std::vector<double> v; for (const P2& p : r) v.push_back(p.x); return v; }
inline std::vector<double> zsOf(const Ring& r) { std::vector<double> v; for (const P2& p : r) v.push_back(p.z); return v; }
inline TowerFace punched(const Rgb& wall, const Rgb& glass, double floor, double pitch) {
  TowerFace f; f.kind = FaceKind::punched; f.wall = wall; f.glass = glass; f.floor = floor; f.pitch = pitch; f.solid = 0.55; f.arched = true; f.material = "ashlar";
  return f;
}
inline TowerFace blankFace(const Rgb& wall, const char* material) { TowerFace f; f.kind = FaceKind::blank; f.wall = wall; f.material = material; return f; }
// the edges of a head band facing −z in front of zLine − 8 (austerlitz.ts:43, gare-de-lest.ts:43, saint-lazare.ts:59)
inline std::vector<int> frontEdgesBefore(const Ring& head, double zLine) {
  std::vector<int> e;
  for (int i = 0; i < (int)head.size(); i++) {
    const P2 a = head[i], b = head[(i + 1) % head.size()];
    const double L = jsOr1(jsHypot({b.x - a.x, b.z - a.z}));
    if ((b.x - a.x) / L > 0.9 && a.z < zLine - 8) e.push_back(i);
  }
  return e;
}

// ---------------------------------------------------------------- bercy.ts:27
inline void gareDeBercy(MeshBuilder& out, const Fit&) {
  const double METAL = surfaceTag("metal"), CONCRETE = surfaceTag("concrete");
  const Rgb brick = hex("#8a5f4b");
  const Rgb concrete = hex("#bdb8ad");
  const Rgb glass{0.24, 0.3, 0.33};
  const Ring ring = BERCY_PARTS().at("hall")[0].ring;
  const double zHall = -144;
  const std::array<std::pair<Ring, double>, 2> parts = {{{clipBox(ring, -100, 100, -200, zHall), 8.2}, {clipBox(ring, -100, -30, zHall, 0), 6.2}}};
  for (const auto& [part, eaves] : parts) {
    if (part.size() < 3) continue;
    TowerFace f; f.kind = FaceKind::bands; f.wall = brick; f.glass = glass; f.floor = eaves; f.solid = 0.45; f.material = "brick";
    faceBand(out, part, 0, eaves, f);
    faceBand(out, part, eaves, eaves + 1.6, blankFace(concrete, "concrete"));
    capPolygon(out, part, eaves + 1.6, hex("#7d7f80"), CONCRETE);
  }
  const ZAt zAt = frontOr(clipBox(ring, -100, 100, -200, zHall), -161);  // bercy.ts:40
  {  // bercy.ts:41
    SignSpec sp; sp.type = "flat"; sp.text = "GARE DE BERCY"; sp.h = 1.0; sp.face = "grotesque"; sp.weight = "bold"; sp.colour = Rgb{0.95, 0.95, 0.92}; sp.lit = "self"; sp.w = 30;
    sign(out, sp, signPoint(-8, 9.0, zAt(-8) - 0.1, SIGN_PI));
  }
  const Ring cover = clipBox(ring, 0, 100, zHall, 300);  // bercy.ts:44
  if (cover.size() >= 3) {
    capPolygon(out, cover, 7.4, shade(concrete, 0.9), CONCRETE);
    capPolygon(out, cover, 8.4, hex("#7d7f80"), CONCRETE);
    faceBand(out, cover, 7.4, 8.4, blankFace(concrete, "concrete"));
    const std::vector<double> xs = xsOf(cover), zs = zsOf(cover);
    for (double z = minOf(zs) + 4; z < maxOf(zs) - 2; z += 12) {
      for (double x : {minOf(xs) + 0.7, maxOf(xs) - 0.7}) block(out, x - 0.35, x + 0.35, z - 0.35, z + 0.35, 0, 7.4, concrete);
    }
  }
  for (const PartRow& c : BERCY_PARTS().at("canopy")) {  // bercy.ts:55
    const Ring& r = c.ring;
    capPolygon(out, r, 4.6, shade(concrete, 0.85), METAL);
    capPolygon(out, r, 5.0, hex("#9a9c9c"), METAL);
    faceBand(out, r, 4.6, 5.0, blankFace(concrete, "concrete"));
    const std::vector<double> xs = xsOf(r), zs = zsOf(r);
    const double x = (minOf(xs) + maxOf(xs)) / 2;
    for (double z = minOf(zs) + 3; z < maxOf(zs) - 2; z += 10) prism(out, x, z, 0.76, 4.6, 0.18, 6, Rgb{0.3, 0.32, 0.33}, METAL);
  }
  platforms(out, BERCY_SHED());
}

// ---------------------------------------------------------------- gare-du-nord.ts:162
inline void gareDuNordShed(MeshBuilder& out, const Fit&) {
  const ShedData& d = NORD_SHED();
  const double xc = -7.4;
  ShedSpec s;
  s.spans = {Span{-d.hx, xc - 20, "gable", 17, 9}, Span{xc - 20, xc + 20, "gable", 23, 13}, Span{xc + 20, d.hx, "gable", 17, 9}};
  s.roof = hex("#5a6064"); s.glass = Rgb{0.5, 0.58, 0.62}; s.iron = Rgb{0.22, 0.27, 0.27}; s.bay = 9; s.ends = ShedEnds{true, true};
  trainShed(out, d, s);
}

inline Span sp(double a, double b, const char* kind, double eaves, double rise, std::optional<double> z0 = std::nullopt, std::optional<double> z1 = std::nullopt) {
  Span s; s.a = a; s.b = b; s.kind = kind; s.eaves = eaves; s.rise = rise; s.z0 = z0; s.z1 = z1; return s;
}
inline ClockOpts clockOpts(std::optional<Rgb> dial, std::optional<Rgb> rim, std::optional<Rgb> marks = std::nullopt, std::optional<Rgb> hands = std::nullopt) {
  ClockOpts o; o.dial = dial; o.rim = rim; o.marks = marks; o.hands = hands; return o;
}
// kit.ts:178 rotated, with V8's Math.cos/sin (kit.hpp's uses std::cos, exact only on the quarter turns it is called with)
inline void rotatedJs(MeshBuilder& out, const MeshBuilder& part, double angle) {
  const double c = jsCos(angle), s = jsSin(angle);
  const uint32_t base = (uint32_t)(out.positions.size() / 3);
  for (size_t i = 0; i < part.positions.size(); i += 3) {
    const double px = part.positions[i], pz = part.positions[i + 2];
    out.positions.insert(out.positions.end(), {px * c + pz * s, part.positions[i + 1], -px * s + pz * c});
    const double nx = part.normals[i], nz = part.normals[i + 2];
    out.normals.insert(out.normals.end(), {nx * c + nz * s, part.normals[i + 1], -nx * s + nz * c});
  }
  for (double v : part.uvs) out.uvs.push_back(v);
  for (double v : part.colors) out.colors.push_back(v);
  for (auto idx : part.indices) out.indices.push_back(base + idx);
}

// ---------------------------------------------------------------- gare-de-lyon.ts:63
inline void gareDeLyon(MeshBuilder& out, const Fit&) {
  const double METAL = surfaceTag("metal");
  const Rgb stone = hex("#e0d5bf");
  const Rgb deep = shade(stone, 0.85);
  const Rgb pale = shade(stone, 1.04);
  const Rgb slate = hex("#4f5762");
  const Rgb glass{0.2, 0.24, 0.27};
  const TowerFace face = punched(stone, glass, 5, 4.2);
  auto part = [&](const char* id) { return partById(LYON_PARTS(), {"head", "tower"}, id).ring; };
  auto frontEdges = [&](const Ring& r) {
    std::vector<int> e;
    for (int i = 0; i < (int)r.size(); i++) {
      const P2 a = r[i], b = r[(i + 1) % r.size()];
      const double L = jsOr1(jsHypot({b.x - a.x, b.z - a.z}));
      if ((b.x - a.x) / L > 0.9 && L > 3) e.push_back(i);
    }
    return e;
  };
  const Ring head = part("w115948337");  // gare-de-lyon.ts:77
  const Ring diderot = part("w115928131");
  mansard(out, head, 20.5, 29.5, face, slate, 3.2, frontEdges(head));
  mansard(out, part("w231098536"), 18, 24.5, face, slate, 3);
  mansard(out, diderot, 20.5, 28, face, slate, 3, frontEdges(diderot));
  mansard(out, part("w115948181"), 18, 25, face, slate, 3);
  { TowerFace f = face; f.floor = 4.6; mansard(out, part("w1161318096"), 14, 14, f, slate); }
  const double x0 = minOf(xsOf(diderot));  // gare-de-lyon.ts:86
  const Ring tower = part("w115948339");
  const double tx0 = minOf(xsOf(tower)), tx1 = maxOf(xsOf(tower));
  const double tz0 = minOf(zsOf(tower)), tz1 = maxOf(zsOf(tower));
  const double x1 = tx0;
  auto zAt = [&](double x) { const double z = jsMin(frontAt(head, x), frontAt(diderot, x)); return std::isfinite(z) ? z : -106.0; };
  const double pavR = x0 + 22;
  const double bays = jsMax(6, jsRound((x1 - x0) / 9.8));
  const double bw = (x1 - x0) / bays;
  for (int i = 0; i < bays; i++) {
    const double xa = x0 + bw * i, xb = xa + bw, xm = (xa + xb) / 2;
    const double zf = zAt(xm);
    block(out, xa, xa + 1.6, zf - 0.6, zf, 0, 9.6, shade(stone, 0.96));
    block(out, xb - 1.6, xb, zf - 0.6, zf, 0, 9.6, shade(stone, 0.96));
    archedPane(out, zf - 0.05, xm, 0.4, bw - 3.6, 8.6, glass);
    archBand(out, zf - 0.08, xm, 0.4 + 8.6 - (bw - 3.6) / 2, (bw - 3.6) / 2, (bw - 3.6) / 2 + 0.7, pale, 12);
    for (double f : {-0.22, 0.22}) {
      pane(out, Face::mz, zf - 0.06, xm + f * bw, 11, 1.7, 4.4, glass);
      block(out, xm + f * bw - 1.1, xm + f * bw + 1.1, zf - 0.5, zf, 10.6, 11.2, pale);
    }
    pane(out, Face::mz, zf - 0.06, xm, 16.8, 1.4, 1.4, glass);
    box(out, xa, 13.4, zf - 0.25, 0.9, 1.2, 0.25, pale, FIXED);
    if (xa >= pavR - 0.1 && xb <= x1 + 0.1) {
      const double zr = zf + 1.2;
      block(out, xm - 1.4, xm + 1.4, zr - 0.4, zr + 2.2, 20.5, 24.4, stone);
      archedPane(out, zr - 0.43, xm, 21, 1.6, 2.6, glass);
      prism(out, xm, zr + 0.9, 24.4, 25.4, 1.6, 4, deep, FIXED, 0.2);
    }
  }
  const double bands[3][3] = {{9.6, 10.6, 0.9}, {15.8, 16.3, 0.6}, {19.2, 20.5, 1.2}};  // gare-de-lyon.ts:123 (all deep)
  for (const auto& bd : bands) {
    for (int i = 0; i < bays; i++) {
      const double xa = x0 + bw * i, zf = zAt(xa + bw / 2);
      block(out, xa, xa + bw, zf - bd[2], zf, bd[0], bd[1], deep);
    }
  }
  for (int i = 0; i < bays; i++) {
    const double xa = x0 + bw * i, zf = zAt(xa + bw / 2);
    block(out, xa, xa + bw, zf - 0.7, zf + 0.2, 20.5, 21.6, pale);
  }
  for (double f : {0.18, 0.5, 0.82}) {  // gare-de-lyon.ts:134
    const double x = pavR + (x1 - pavR) * f;
    const double zf = zAt(x);
    block(out, x - 3, x + 3, zf + 0.4, zf + 3.4, 20.5, 26, stone);
    for (double d : {-1.6, 0.0, 1.6}) statue(out, x + d, 26, zf + 1.8, d == 0 ? 4 : 3.2, pale, false);
    box(out, x, 23.5, zf + 0.38, 1.8, 1.8, 0.1, deep, FIXED);
  }
  {  // gare-de-lyon.ts:142 the Diderot pavilion
    const double zf = zAt((x0 + pavR) / 2) - 1;
    block(out, x0, pavR, zf, zf + 30, 0, 23.5, stone);
    block(out, x0 - 0.4, pavR + 0.4, zf - 0.8, zf + 30.4, 22.3, 23.5, deep);
    for (double x : {x0 + 2.2, pavR - 2.2}) block(out, x - 1.4, x + 1.4, zf - 0.6, zf, 0, 22.3, shade(stone, 1.02));
    archBand(out, zf - 0.85, (x0 + pavR) / 2, 23.5, 0.01, 7.5, stone, 14);
    statue(out, (x0 + pavR) / 2, 23.5, zf - 0.9, 4.2, pale, false);
    engraved(out, "GARE DE LYON", (x0 + pavR) / 2, 10.1, zf - 0.95, 0.9, pavR - x0 - 6);  // gare-de-lyon.ts:150
    const double cx = (x0 + pavR) / 2, cz = zf + 12, hw = (pavR - x0) / 2 - 1;
    for (int k = 0; k < 4; k++) {
      const double t0 = k / 4.0, t1 = (k + 1) / 4.0;
      const double w0 = hw * (1 - 0.55 * std::pow(t0, 1.4)), w1 = hw * (1 - 0.55 * std::pow(t1, 1.4));
      const double y0 = 23.5 + 12 * t0, y1 = 23.5 + 12 * t1;
      frustum(out, cx, cz, y0, y1, w0, w1, slate, METAL);
    }
    frustum(out, cx, cz, 35.5, 35.8, hw * 0.47, hw * 0.47, deep);
    prism(out, cx, cz, 35.8, 38.5, 1.6, 8, slate, METAL, 0.5);
  }
  {  // gare-de-lyon.ts:164 the clock tower
    const double cx = (tx0 + tx1) / 2, cz = (tz0 + tz1) / 2;
    const double hw = jsMax(4.4, jsMin(5.6, (tx1 - tx0) / 2));
    const double ASH = surfaceTag("ashlar");
    auto sq = [&](double y0, double y1, double w, const Rgb& c) { frustum(out, cx, cz, y0, y1, w, w, c, ASH); };
    const double dirs[4][2] = {{0, -1}, {1, 0}, {0, 1}, {-1, 0}};
    sq(0, 4, hw + 0.4, shade(stone, 0.94));
    sq(4, 40, hw, stone);
    for (const auto& dn : dirs) {
      const double nx = dn[0], nz = dn[1], tx = -nz, tz = nx;
      for (int s : {-1, 1}) box(out, cx + nx * (hw + 0.25) + tx * s * (hw - 0.8), 22, cz + nz * (hw + 0.25) + tz * s * (hw - 0.8),
                                std::fabs(tx) * 0.8 + 0.25, 18, std::fabs(tz) * 0.8 + 0.25, shade(stone, 1.03), FIXED);
      for (double y : {8, 15, 22, 29, 34}) box(out, cx + nx * (hw + 0.05), y, cz + nz * (hw + 0.05), std::fabs(tx) * 0.55 + 0.04, 1.6, std::fabs(tz) * 0.55 + 0.04, glass, FIXED);
    }
    sq(40, 41.2, hw + 0.6, deep);
    sq(41.2, 50.5, hw + 0.2, stone);
    for (const auto& dn : dirs) {
      const double nx = dn[0], nz = dn[1];
      clockFace(out, cx + nx * (hw + 0.2), 45.8, cz + nz * (hw + 0.2), nx, nz, 3.2, clockOpts(Rgb{0.95, 0.95, 0.93}, Rgb{0.18, 0.3, 0.62}, Rgb{0.16, 0.26, 0.6}, Rgb{0.12, 0.14, 0.2}));
    }
    const int corners[4][2] = {{-1, -1}, {1, -1}, {1, 1}, {-1, 1}};
    for (const auto& sc : corners) {
      const int sx = sc[0], sz = sc[1];
      frustum(out, cx + sx * (hw - 0.3), cz + sz * (hw - 0.3), 41.2, 51.5, 0.75, 0.65, shade(stone, 1.03));
      prism(out, cx + sx * (hw - 0.3), cz + sz * (hw - 0.3), 51.5, 53, 0.8, 6, deep, FIXED, 0.2);
    }
    sq(50.5, 51.8, hw + 0.8, deep);
    sq(51.8, 55, hw - 0.4, stone);
    for (const auto& dn : dirs) {
      const double nx = dn[0], nz = dn[1];
      box(out, cx + nx * (hw - 0.35), 53.4, cz + nz * (hw - 0.35), std::fabs(nz) * 0.7 + 0.04, 0.7, std::fabs(nx) * 0.7 + 0.04, glass, FIXED);
    }
    const Rgb dome = hex("#8d9aa6");
    for (int k = 0; k < 6; k++) {
      const double a0 = (k / 6.0) * (M_PI / 2), a1 = ((k + 1) / 6.0) * (M_PI / 2);
      prism(out, cx, cz, 55 + jsSin(a0) * 6.5, 55 + jsSin(a1) * 6.5, (hw - 0.2) * jsCos(a0) + 0.6, 12, dome, METAL, (hw - 0.2) * jsCos(a1) + 0.6);
    }
    prism(out, cx, cz, 61.5, 64.2, 1.3, 8, stone, FIXED, 1.1);
    prism(out, cx, cz, 64.2, 65.4, 1.5, 8, dome, METAL, 0.3);
    prism(out, cx, cz, 65.4, 67, 0.1, 4, Rgb{0.2, 0.2, 0.2}, FIXED, 0.04);
  }
  std::vector<double> xs;  // gare-de-lyon.ts:205
  for (const Ring& r : LYON_SHED().sheds) for (const P2& p : r) xs.push_back(p.x);
  const double sa = minOf(xs), sb = maxOf(xs), sm = (sa + sb) / 2;
  ShedSpec s;
  s.spans = {sp(sa, sm, "gable", 20, 10), sp(sm, sb, "gable", 20, 10)};
  s.roof = hex("#595242"); s.glass = Rgb{0.5, 0.57, 0.6}; s.iron = Rgb{0.24, 0.26, 0.26}; s.bay = 10; s.ends = ShedEnds{true, true};
  trainShed(out, LYON_SHED(), s);
}

// ---------------------------------------------------------------- austerlitz.ts:31
inline void gareDAusterlitz(MeshBuilder& out, const Fit&) {
  const Rgb stone = hex("#ddd2bb");
  const Rgb deep = shade(stone, 0.85);
  const Rgb pale = shade(stone, 1.04);
  const Rgb slate = hex("#4c5562");
  const Rgb glass{0.2, 0.24, 0.27};
  const TowerFace face = punched(stone, glass, 5, 4.4);
  const Ring ring = AUSTERLITZ_PARTS().at("outline")[0].ring;
  const double zHead = -118, zHall = 30.8;
  const double hallA = -26, hallB = 26;
  const Ring head = clipBox(ring, -200, 200, -200, zHead);
  mansard(out, head, 17.5, 24, face, slate, 2.8, frontEdgesBefore(head, zHead));
  const ZAt zAt = frontOr(head, -140);
  const double hx0 = minOf(xsOf(head)), hx1 = maxOf(xsOf(head));
  RangeOpts ro; ro.stone = stone; ro.glass = glass; ro.eaves = 17.5; ro.arcade = 6.5; ro.pitch = 6.4; ro.paired = false; ro.dormers = true;
  range(out, hx0 + 1, -9, zAt, ro);
  range(out, 9, hx1 - 1, zAt, ro);
  {  // austerlitz.ts:52
    const double z = zAt(0) - 0.8;
    block(out, -9, 9, z, zHead, 0, 18.5, stone);
    archedPane(out, z - 0.05, 0, 0.3, 5.4, 8, Rgb{0.22, 0.27, 0.25});
    archBand(out, z - 0.08, 0, 5.6, 2.7, 3.5, pale, 12);
    engraved(out, "CHEMIN DE FER D'ORL\u00C9ANS", 0, 10.2, z - 0.1, 0.75, 15);
    for (double f : {-0.33, 0.33}) archedPane(out, z - 0.05, f * 18, 11.5, 1.8, 4, glass);
    block(out, -9.4, 9.4, z - 0.8, zHead, 17.2, 18.5, deep);
    block(out, -3.4, 3.4, z + 0.4, z + 3, 18.5, 24.2, stone);
    clockFace(out, 0, 21.4, z + 0.38, 0, -1, 1.6);
    pediment(out, -3.8, 3.8, z + 0.3, 24.2, 2.6, 2.8, stone);
    statue(out, -2.6, 18.5, z + 0.1, 2.6, pale, false);
    statue(out, 2.6, 18.5, z + 0.1, 2.6, pale, false);
  }
  const double sides[4][4] = {{-200, hallA, zHead, -90}, {-200, hallA, -72, zHall}, {hallB, 200, zHead, -90}, {hallB, 200, -72, zHall}};
  for (const auto& sd : sides) {  // austerlitz.ts:70
    const Ring side = clipBox(ring, sd[0], sd[1], sd[2], sd[3]);
    if (side.size() < 3) continue;
    TowerFace f = face; f.floor = 5.3;
    faceBand(out, side, 0, 16, f);
    faceBand(out, side, 16, 17.2, blankFace(deep, "ashlar"));
    capPolygon(out, side, 17.2, hex("#666b6e"), surfaceTag("metal"));
  }
  const std::vector<double> tx = xsOf(clipBox(ring, -200, 200, zHall + 1, 200));  // austerlitz.ts:80
  const double ta = minOf(tx), tb = maxOf(tx), tm = (ta + tb) / 2;
  ShedSpec s;
  s.spans = {sp(hallA, hallB, "arch", 16, 18, zHead, zHall), sp(ta, tm, "gable", 8.5, 3.5, zHall), sp(tm, tb, "gable", 8.5, 3.5, zHall)};
  s.roof = hex("#5c6064"); s.glass = Rgb{0.52, 0.6, 0.63}; s.iron = Rgb{0.24, 0.26, 0.27}; s.bay = 10; s.glazed = 0.42; s.ends = ShedEnds{true, true}; s.snap = 0;
  trainShed(out, AUSTERLITZ_SHED(), s);
}

// ---------------------------------------------------------------- gare-de-lest.ts:30
inline void gareDeLest(MeshBuilder& out, const Fit&) {
  const Rgb stone = hex("#ddd3be");
  const Rgb deep = shade(stone, 0.85);
  const Rgb pale = shade(stone, 1.04);
  const Rgb slate = hex("#535b64");
  const Rgb glass{0.2, 0.24, 0.27};
  const Rgb bars{0.25, 0.28, 0.27};
  const TowerFace face = punched(stone, glass, 5, 4.4);
  const Ring ring = simplifyRing(EST_PARTS().at("outline")[0].ring, 2, 0.12);
  const double zBack = -163;
  const Ring head = clipBox(ring, -200, 200, -200, zBack);
  mansard(out, head, 20, 26, face, slate, 2.8, frontEdgesBefore(head, zBack));
  const Ring rest = clipBox(ring, -200, 200, zBack, 200);
  { TowerFace f = face; f.floor = 6.2; faceBand(out, rest, 0, 12.5, f); }
  capPolygon(out, rest, 12.5, hex("#666b6e"), surfaceTag("metal"));
  const ZAt zAt = frontOr(head, -182.5);
  const double zp = -187.6;  // gare-de-lest.ts:54
  const double px0 = -88, px1 = 88;
  const double n = jsRound((px1 - px0) / 5.6);
  for (int i = 0; i <= n; i++) {
    const double x = px0 + ((px1 - px0) * i) / n;
    block(out, x - 0.55, x + 0.55, zp, zp + 0.9, 0, 7.4, shade(stone, 0.97));
    if (i < n) archBand(out, zp - 0.02, x + (px1 - px0) / n / 2, 5.4, (px1 - px0) / n / 2 - 0.55, (px1 - px0) / n / 2 + 0.05, pale, 8);
  }
  block(out, px0 - 0.6, px1 + 0.6, zp - 0.3, zp + 1, 7.4, 9.4, deep);
  block(out, px0 - 0.6, px1 + 0.6, zp - 0.4, zp + 0.6, 9.4, 10.2, pale);
  block(out, px0, px1, zp, -182.4, 9.2, 9.4, Rgb{0.42, 0.5, 0.53});
  engraved(out, "GARE DE L'EST", 0, 8.4, zp - 0.36, 0.9, 20);
  { RangeOpts ro; ro.stone = stone; ro.glass = glass; ro.eaves = 20; ro.arcade = 9.4; ro.dormers = true; range(out, -24.6, 24.1, zAt, ro); }
  clockFace(out, 0, 17.2, zAt(0) - 0.4, 0, -1, 1.2);
  const double pavs[4][2] = {{-88.1, -76.4}, {-38.1, -26.8}, {26.1, 37.7}, {75.9, 87.6}};
  for (const auto& ab : pavs) {  // gare-de-lest.ts:72
    const double a = ab[0], b = ab[1];
    const double z = jsMin(zAt((a + b) / 2), -186);
    block(out, a, b, z, zBack, 0, 22, stone);
    for (double y : {11.0, 16.2}) for (double f : {0.3, 0.7}) archedPane(out, z - 0.05, a + (b - a) * f, y, 1.8, 3.6, glass);
    block(out, a - 0.4, b + 0.4, z - 0.7, zBack, 20.6, 22, deep);
    block(out, a, b, z - 0.3, zBack, 22, 23.3, pale);
  }
  for (const auto& cw : {std::make_pair(-57.2, std::string("STRASBOURG")), std::make_pair(57.0, std::string("VERDUN"))}) {  // gare-de-lest.ts:81
    const double cx = cw.first; const std::string& who = cw.second;
    const double w = 34, z = zAt(cx) - 0.2;
    block(out, cx - w / 2, cx + w / 2, z, zBack, 0, 12.6, stone);
    pediment(out, cx - w / 2 - 0.4, cx + w / 2 + 0.4, z - 0.4, 12.6, 16.5, zBack - z, stone);
    GlazedArchOpts go; go.pitch = 1.8; go.fan = true; go.transoms = std::vector<double>{};
    glazedArch(out, z - 0.45, cx, 13.4, 25, 12.5, glass, bars, go);
    archBand(out, z - 0.5, cx, 13.4, 12.5, 14, pale, 20);
    block(out, cx - w / 2 - 0.6, cx + w / 2 + 0.6, z - 1.1, z, 12.2, 13.4, deep);
    statue(out, cx, 29.1, z + 0.8, 4.4, pale);
    for (double f : {-0.33, 0.0, 0.33}) archedPane(out, z - 0.05, cx + f * w, 0.4, 6, 8, glass);
    engraved(out, who, cx, 11.4, z - 1.16, 0.7, 12);
  }
  ShedSpec s;  // gare-de-lest.ts:96
  s.spans = {sp(-72.2, -42.2, "arch", 12.6, 14.5, zBack), sp(42, 72, "arch", 12.6, 14.5, zBack)};
  s.roof = hex("#5a6166"); s.glass = Rgb{0.5, 0.58, 0.62}; s.iron = Rgb{0.24, 0.27, 0.27}; s.bay = 8; s.glazed = 0.6; s.ends = ShedEnds{false, true}; s.snap = 0;
  trainShed(out, EST_SHED(), s);
  CanopyOpts co; co.colour = hex("#5d6660");
  canopies(out, EST_SHED(), -98, 190, co);
}

// ---------------------------------------------------------------- saint-lazare.ts:50
inline void gareSaintLazare(MeshBuilder& out, const Fit&) {
  const char* HALLS = "w67825345";
  const int HALL_WEST[2] = {0, 6};
  const char* FRONT = "w402381719";
  const char* EAST_WING = "w67825343";
  const double Z_BACK = -76;
  const int SPANS = 12;
  const double WING_EAVES = 17;
  const double DECK = 6;
  const Rgb DECK_GREEN{0.36, 0.45, 0.3};
  const double EAST_SHED[2] = {110, 60};
  const double HEAD_TUCK = 8;
  const double WEST_X = -92;
  const double EAST_X = 100;
  auto part = [&](const char* id) { return partById(LAZARE_PARTS(), {"p"}, id).ring; };
  const Rgb stone = hex("#d8ccb4");
  const Rgb deep = shade(stone, 0.85);
  const Rgb slate = hex("#4e5560");
  const Rgb glass{0.2, 0.24, 0.27};
  const TowerFace face = punched(stone, glass, 5.2, 4.4);
  const Ring ring = LAZARE_PARTS().at("outline")[0].ring;
  const double zBack = Z_BACK;
  const Ring head = clipBox(ring, -200, 200, -200, zBack);
  mansard(out, head, 22, 30.5, face, slate, 3.4, frontEdgesBefore(head, zBack));
  const ZAt zAt = frontOr(head, -120);
  const std::vector<double> xs = xsOf(head);
  const double x0 = minOf(xs) + 6, x1 = maxOf(xs) - 6;
  const double pav = 22;
  { RangeOpts ro; ro.stone = stone; ro.glass = glass; ro.eaves = 22; ro.arcade = 9; ro.dormers = true; ro.pitch = 9.4; range(out, x0 + pav, x1 - pav, zAt, ro); }
  engraved(out, "GARE  SAINT-LAZARE", (x0 + x1) / 2, 9.5, zAt(0) - 0.96, 1.0, 40);
  {  // saint-lazare.ts:71
    const double z = zAt(0) + 0.6;
    block(out, -5, 5, z - 0.6, z + 3, 22, 28.5, stone);
    pediment(out, -5.6, 5.6, z - 0.7, 28.5, 3.4, 3.6, stone);
    clockFace(out, 0, 25.6, z - 0.62, 0, -1, 2.2);
  }
  const double pavs[2][2] = {{x0, x0 + pav}, {x1 - pav, x1}};
  for (const auto& ab : pavs) {  // saint-lazare.ts:78
    const double a = ab[0], b = ab[1];
    const double cx = (a + b) / 2;
    const double z = zAt(cx) - 1;
    block(out, a, b, z, zBack, 0, 23.5, stone);
    { RangeOpts ro; ro.stone = stone; ro.glass = glass; ro.eaves = 23.5; ro.arcade = 9; ro.pitch = 11; ro.paired = false; range(out, a, b, [z](double) { return z; }, ro); }
    block(out, a - 0.5, b + 0.5, z - 1, zBack + 0.5, 22.2, 23.5, deep);
    const double hw = (b - a) / 2 - 0.6, hd = jsMin(hw, (zBack - z) / 2 - 0.6);
    const double cz = (z + zBack) / 2;
    for (int k = 0; k < 4; k++) {
      const double t0 = k / 4.0, t1 = (k + 1) / 4.0;
      const double s0 = 1 - 0.5 * std::pow(t0, 1.5), s1 = 1 - 0.5 * std::pow(t1, 1.5);
      frustum(out, cx, cz, 23.5 + 13 * t0, 23.5 + 13 * t1, hw * s0, hw * s1, slate, surfaceTag("metal"), hd * s0, hd * s1);
    }
    block(out, cx - 2.6, cx + 2.6, cz - hd * 0.86 - 0.8, cz - hd * 0.8, 27, 31.6, stone);
    archedPane(out, cz - hd * 0.86 - 0.83, cx, 28, 2.4, 2.6, glass);
    frustum(out, cx, cz, 36.5, 37.2, hw * 0.52, hw * 0.5, deep, FIXED, hd * 0.52, hd * 0.5);
    prism(out, cx, cz, 37.2, 40.5, 0.12, 4, Rgb{0.2, 0.2, 0.2}, FIXED, 0.04);
  }
  const Ring front = part(FRONT);  // saint-lazare.ts:98
  for (const Ring& w : {clipBox(front, -400, WEST_X, zBack, 400), clipBox(front, EAST_X, 400, zBack, 400)}) {
    if (w.size() >= 3) mansard(out, w, WING_EAVES, WING_EAVES, face, slate);
  }
  mansard(out, part(EAST_WING), DECK, DECK, blankFace(deep, "ashlar"), DECK_GREEN);
  const Ring hallRing = part(HALLS);  // saint-lazare.ts:106
  const P2 wa = hallRing[HALL_WEST[0]], wb = hallRing[HALL_WEST[1]];
  const double turn = jsAtan2(wa.x - wb.x, wa.z - wb.z);
  const double c = jsCos(turn), sn = jsSin(turn);
  auto inShed = [&](const Ring& r) { Ring o; for (const P2& p : r) o.push_back({p.x * c - p.z * sn, p.x * sn + p.z * c}); return o; };
  const Ring tuck = clipBox(LAZARE_PARTS().at("outline")[0].ring, -400, 400, zBack - HEAD_TUCK, zBack + 1);
  const Ring eastTracks = clipBox(part(EAST_WING), -400, EAST_SHED[0], -400, EAST_SHED[1]);
  ShedData halls = LAZARE_SHED();
  halls.sheds = {inShed(hallRing), inShed(tuck), inShed(eastTracks)};
  halls.platforms.clear();
  for (const Ring& r : LAZARE_SHED().platforms) halls.platforms.push_back(inShed(r));
  out.grounds.push_back(hallRing);
  const Ring hs = inShed(hallRing);
  const double sa = inShed(Ring{wa})[0].x, sb = maxOf(xsOf(hs));
  const double w = (sb - sa) / SPANS;
  const int mid = (int)std::floor(SPANS / 2.0) - 1;
  MeshBuilder sheds;
  ShedSpec s;
  s.fit = true;
  for (int i = 0; i < SPANS; i++) s.spans.push_back(sp(sa + w * i, sa + w * (i + 1), "gable", i == mid ? 16 : 14, i == mid ? 9 : 6));
  s.roof = hex("#555b5f"); s.glass = Rgb{0.5, 0.58, 0.62}; s.iron = Rgb{0.24, 0.27, 0.27}; s.bay = 11; s.ends = ShedEnds{true, true};
  trainShed(sheds, halls, s);
  rotatedJs(out, sheds, turn);
}

// ---------------------------------------------------------------- gare-du-nord.ts:26
inline void gareDuNord(MeshBuilder& out, const Fit& fit) {
  const Rgb stone = hex("#ddd2bb");
  const Rgb deep = shade(stone, 0.86);
  const Rgb pale = shade(stone, 1.04);
  const Rgb glass{0.2, 0.25, 0.28};
  const Rgb bars{0.24, 0.28, 0.27};
  const Rgb roofC = hex("#5d6266");
  const Ring ring = ringOf(fit);
  double x0 = INF, x1 = -INF;
  const double zf0 = minOf(zsOf(ring));
  for (size_t i = 0; i < ring.size(); i++) {
    const P2 a = ring[i], b = ring[(i + 1) % ring.size()];
    if (std::fabs(a.z - zf0) < 2.5 && std::fabs(b.z - zf0) < 2.5) { x0 = jsMin(jsMin(x0, a.x), b.x); x1 = jsMax(jsMax(x1, a.x), b.x); }
  }
  if (!std::isfinite(x0)) { x0 = -fit.hx; x1 = fit.hx; }
  const double zf = std::isfinite(frontAt(ring, (x0 + x1) / 2)) ? frontAt(ring, (x0 + x1) / 2) : zf0;
  const double xc = (x0 + x1) / 2;
  const double back = zf + 22;
  const double wingH = 19;
  { BodyOpts bo; bo.roofRise = 1.4; bo.plainFront = true; body(out, ring, wingH, punched(stone, glass, 6.3, 4.6), roofC, bo); }
  const double cw = 21;  // gare-du-nord.ts:52
  const double pier = 8.5;
  for (int s : {-1, 1}) {
    const double pa = xc + s * (cw - pier), pb = xc + s * cw;
    const double l = jsMin(pa, pb), r = jsMax(pa, pb);
    block(out, l, r, zf - 1.8, back, 0, 33, stone);
    for (double f : {0.27, 0.73}) pilaster(out, l + (r - l) * f, zf - 1.8, 3, 29.5, 2.1, stone);
    block(out, l - 0.3, r + 0.3, zf - 2.5, back, 29.5, 33, pale);
    engraved(out, "NORD", (l + r) / 2, 31.2, zf - 2.56, 1.3, r - l - 1.5);
    block(out, l - 0.5, r + 0.5, zf - 2.8, back, 33, 34.2, deep);
    for (double f : {0.3, 0.7}) statue(out, l + (r - l) * f, 34.2, zf - 1.2, 5.5, pale);
    pane(out, Face::mz, zf - 1.8, (l + r) / 2, 24, 1.8, 1.8, deep, 0.06);
  }
  const double aw = 2 * (cw - pier) - 1.5;  // gare-du-nord.ts:68
  const double spring = 19;
  block(out, xc - cw + pier, xc + cw - pier, zf - 0.9, back, 0, 33, stone);
  { GlazedArchOpts go; go.pitch = 2.3; go.transoms = std::vector<double>{16.6, spring}; glazedArch(out, zf - 0.95, xc, 12.4, aw, spring + aw / 2 - 12.4, glass, bars, go); }
  archBand(out, zf - 1.0, xc, spring, aw / 2, aw / 2 + 1.3, pale, 20);
  clockFace(out, xc, spring + 2.6, zf - 1.15, 0, -1, 1.35, clockOpts(Rgb{0.95, 0.94, 0.9}, Rgb{0.75, 0.62, 0.3}));
  for (int i = 0; i < 7; i++) statue(out, xc - aw / 2 + 1.6 + ((aw - 3.2) * i) / 6, 12.4, zf - 1.6, 4, pale);
  block(out, xc - aw / 2, xc + aw / 2, zf - 2.2, zf - 0.9, 11.4, 12.4, deep);
  block(out, xc - cw - 0.5, xc + cw + 0.5, zf - 2.8, back, 33, 34.2, deep);
  pediment(out, xc - cw - 0.5, xc + cw + 0.5, zf - 2.0, 34.2, 6.4, back - zf + 2, stone);
  block(out, xc - 1.6, xc + 1.6, zf - 1.6, zf + 1.6, 39.6, 41.6, deep);
  statue(out, xc, 41.6, zf, 5.5, pale, false);
  colonnade(out, xc - aw / 2, xc + aw / 2, zf - 0.9, 0.6, 9.4, 6, stone, glass, 0.6);
  block(out, xc - aw / 2 - 0.3, xc + aw / 2 + 0.3, zf - 2.3, zf - 0.9, 9.4, 11.4, pale);
  engraved(out, "GARE  DU  NORD", xc, 10.4, zf - 2.36, 1.0, aw - 4);
  for (int s : {-1, 1}) {  // gare-du-nord.ts:88
    const double inner = xc + s * cw, outer = xc + s * (cw + 16);
    const double l = jsMin(inner, outer), r = jsMax(inner, outer);
    block(out, l, r, zf - 0.9, back, 0, 24, stone);
    const double yi = 30, yo = 24;
    const double xi = inner, xo = outer;
    out.quad({V3{xo, yo, zf - 0.9}, V3{xi, yo, zf - 0.9}, V3{xi, yi, zf - 0.9}, V3{xi, yi, zf - 0.9}}, {0, 0, -1}, UV, stone, 0);
    out.quad({V3{xo, yo, zf - 0.9}, V3{xi, yi, zf - 0.9}, V3{xi, yi, back}, V3{xo, yo, back}}, {s * -0.35, 0.94, 0}, UV, roofC, 0);
    beam(out, {xo, yo + 0.1, zf - 1.3}, {xi, yi + 0.1, zf - 1.3}, 0.45, deep, 0.55);
    const double bx = (l + r) / 2;
    { GlazedArchOpts go; go.pitch = 2.4; go.transoms = std::vector<double>{17.6}; glazedArch(out, zf - 0.95, bx, 12.4, 9.6, 13.6, glass, bars, go); }
    archBand(out, zf - 1.0, bx, 12.4 + 13.6 - 4.8, 4.8, 5.8, pale, 12);
    for (double f : {0.3, 0.7}) statue(out, l + (r - l) * f, 12.4, zf - 1.6, 4, pale);
    block(out, l + 1, r - 1, zf - 2.2, zf - 0.9, 11.4, 12.4, deep);
    colonnade(out, l + 1.2, r - 1.2, zf - 0.9, 0.6, 9.4, 4, stone, glass, 0.55);
    block(out, l + 0.8, r - 0.8, zf - 2.3, zf - 0.9, 9.4, 11.4, pale);
    const double p0 = s > 0 ? r : l - 4, p1 = s > 0 ? r + 4 : l;
    block(out, p0, p1, zf - 1.6, back, 0, 27.5, stone);
    pilaster(out, (p0 + p1) / 2, zf - 1.6, 3, 25, 2, stone);
    block(out, p0 - 0.3, p1 + 0.3, zf - 2.2, back, 25, 27.5, pale);
    engraved(out, "NORD", (p0 + p1) / 2, 26.2, zf - 2.26, 0.9, 3.2);
    block(out, p0 - 0.5, p1 + 0.5, zf - 2.5, back, 27.5, 28.4, deep);
    for (double f : {0.28, 0.72}) statue(out, p0 + (p1 - p0) * f, 28.4, zf - 1.4, 4.4, pale);
  }
  const double wingIn = cw + 20;  // gare-du-nord.ts:117
  const double pav = 15;
  for (int s : {-1, 1}) {
    const double end = s > 0 ? x1 : x0;
    const double a = xc + s * wingIn, b = end - s * pav;
    const double l = jsMin(a, b), r = jsMax(a, b);
    if (r - l > 4) {
      const double n = jsMax(3, jsRound((r - l) / 4.6));
      for (int i = 0; i <= n; i++) {
        const double x = l + ((r - l) * i) / n;
        block(out, x - 0.5, x + 0.5, zf - 0.8, zf, 0.6, 10, shade(stone, 1.02));
        block(out, x - 0.45, x + 0.45, zf - 0.5, zf, 11.2, 17.6, shade(stone, 1.02));
      }
      for (int i = 0; i < n; i++) {
        const double x = l + ((r - l) * (i + 0.5)) / n;
        pane(out, Face::mz, zf - 0.02, x, 1, (r - l) / n - 1.6, 8.4, glass);
        archedPane(out, zf - 0.03, x, 12.2, (r - l) / n - 1.8, 5.2, glass);
      }
      block(out, l, r, zf - 0.9, zf, 10, 11.2, pale);
      block(out, l, r, zf - 1.1, zf, 17.6, 19, deep);
      block(out, l, r, zf - 0.6, zf, 19, 20.4, stone);
    }
    const double pl = jsMin(end, end - s * pav), pr = jsMax(end, end - s * pav);
    block(out, pl, pr, zf - 1.2, back, 0, 25, stone);
    for (double x : {pl + 1.3, pr - 1.3}) pilaster(out, x, zf - 1.2, 2, 22.5, 2.2, stone);
    for (int i = 0; i < 3; i++) {
      const double x = pl + 4 + ((pav - 8) * (i + 0.5)) / 3;
      archedPane(out, zf - 1.23, x, 12.6, 2.4, 6, glass);
      pane(out, Face::mz, zf - 1.23, x, 1.2, 2.6, 8, glass);
    }
    block(out, pl - 0.3, pr + 0.3, zf - 1.8, back, 22.5, 25, pale);
    engraved(out, "NORD", (pl + pr) / 2, 23.7, zf - 1.86, 1.0, pav - 5);
    block(out, pl - 0.5, pr + 0.5, zf - 2.0, back, 25, 26, deep);
    block(out, pl, pr, zf - 1.0, back, 26, 27.6, stone);
    statue(out, s > 0 ? pr - 1.2 : pl + 1.2, 27.6, zf - 0.4, 4, pale);
  }
}

// ---------------------------------------------------------------- batch2/atlantique.ts:26 jardinAtlantiqueTop (the garden on Montparnasse's deck)
using EN = std::array<double, 2>;
inline std::vector<EN> oblong(double e, double n, double u, double v, double b) {  // atlantique.ts:18
  const double t = (b * M_PI) / 180, ux = jsSin(t), uz = jsCos(t), vx = uz, vz = -ux;
  return {EN{e - ux * u - vx * v, n - uz * u - vz * v}, EN{e + ux * u - vx * v, n + uz * u - vz * v}, EN{e + ux * u + vx * v, n + uz * u + vz * v}, EN{e - ux * u + vx * v, n - uz * u + vz * v}};
}
inline Ring toRing(const std::vector<EN>& r) { Ring o; for (const EN& p : r) o.push_back({p[0], p[1]}); return o; }
inline void tagBlock(MeshBuilder& out, double x0, double x1, double z0, double z1, double y0, double y1, const Rgb& colour, double tag = 0) {  // batch2/tag.ts:5
  box(out, (x0 + x1) / 2, (y0 + y1) / 2, (z0 + z1) / 2, (x1 - x0) / 2, (y1 - y0) / 2, (z1 - z0) / 2, colour, tag);
}
struct JardinTop { MeshBuilder mesh; std::vector<std::vector<EN>> woods; };
inline JardinTop jardinAtlantiqueTop(double y) {
  JardinTop res;
  MeshBuilder& out = res.mesh;
  const Rgb LAWN = hex("#3f5a2a"), LAWN_DK = hex("#37502a"), PAVE = hex("#928c7c"), WALK = hex("#8a8270"), TEAK = hex("#4e3d2c"), COURT = hex("#233f70"), LINE = hex("#c8ccd0"), VENT = hex("#5f6464"), STEEL = hex("#7f8588");
  const Rgb BLOSSOM[3] = {hex("#6f4c86"), hex("#c8c6c0"), hex("#4c5f9a")};
  auto flat = [&](const std::vector<EN>& r, double h, const Rgb& c, double tag = 0) { capPolygon(out, toRing(r), y + h, c, tag); };
  const std::vector<EN> lawnA = {{-60, -12}, {-14, 51}, {0, 42}, {-1, 17}, {-16, 5}, {-26, -4}, {-39, -5}};
  const std::vector<EN> lawnB = {{0, -47}, {-16, -42}, {-10, -10}, {12, -5}, {23, 21}, {43, 8}, {18, -36}};
  flat(lawnA, 0.04, LAWN);
  flat(lawnB, 0.04, LAWN_DK);
  for (const auto& r : {oblong(0, 0, 66, 2.2, 37), oblong(45, 42, 22, 5, 37), oblong(-40, -56, 18, 3.5, 37), oblong(-5, -68, 12, 3.5, 100), oblong(15, -60, 10, 3, 55)}) flat(r, 0.07, WALK);
  flat(oblong(-40, 12, 62, 3, 37), 0.09, TEAK, surfaceTag("planks"));
  const double cs[5][2] = {{-91, -29}, {-79, -1}, {-58, 21}, {-38, 56}, {-5, 77}};
  for (const auto& en : cs) {  // atlantique.ts:42
    const double e = en[0], n = en[1];
    flat(oblong(e, n, 14, 8, 127), 0.06, COURT);
    flat(oblong(e, n, 11, 5.5, 127), 0.08, shade(COURT, 1.2));
    flat(oblong(e, n, 0.08, 5.5, 127), 0.1, LINE);
    for (double s : {-5.5, 5.5}) {
      const double t = (37 * M_PI) / 180;
      flat(oblong(e + jsSin(t) * s, n + jsCos(t) * s, 11, 0.06, 127), 0.1, LINE);
    }
    const std::vector<EN> q = oblong(e, n, 14, 8, 127);
    for (int k = 0; k < 4; k++) {
      const double ax = q[k][0], az = q[k][1], bx = q[(k + 1) % 4][0], bz = q[(k + 1) % 4][1];
      const int m = 5;
      for (int i = 0; i < m; i++) { const double x = ax + ((bx - ax) * i) / m, z = az + ((bz - az) * i) / m; tagBlock(out, x - 0.05, x + 0.05, z - 0.05, z + 0.05, y, y + 4, shade(COURT, 0.5)); }
      strut(out, {ax, y + 4, az}, {bx, y + 4, bz}, 0.05, 0.05, shade(COURT, 0.5));
    }
  }
  const double beds[8][3] = {{-48, -10, 8}, {-30, 26, 10}, {-14, 44, 6}, {8, -24, 9}, {30, 4, 8}, {14, 10, 5}, {40, 30, 7}, {-8, -58, 6}};
  for (int k = 0; k < 8; k++) {  // atlantique.ts:57
    const Ring q = toRing(oblong(beds[k][0], beds[k][1], beds[k][2], 0.9, 37 + (k % 2 ? 6 : -6)));
    capPolygon(out, q, y + 0.45, BLOSSOM[k % 3], surfaceTag("blossom"));
    for (int i = 0; i < 4; i++) { const P2 a = q[i], b = q[(i + 1) % 4]; out.quad({V3{a.x, y, a.z}, V3{b.x, y, b.z}, V3{b.x, y + 0.45, b.z}, V3{a.x, y + 0.45, a.z}}, {b.z - a.z, 0, a.x - b.x}, UV, shade(BLOSSOM[k % 3], 0.7), surfaceTag("foliage")); }
  }
  {
    const double t = (37 * M_PI) / 180, E = jsSin(t), N = jsCos(t);
    for (int i = 0; i < 9; i++) tagBlock(out, -80 + E * i * 13 - 1.1, -80 + E * i * 13 + 1.1, -14 + N * i * 13 - 1.1, -14 + N * i * 13 + 1.1, y, y + 1.4, hex("#2c3e22"), surfaceTag("clipped"));
  }
  std::vector<EN> hex6;  // atlantique.ts:67
  for (int k = 0; k < 6; k++) hex6.push_back({jsCos((k / 6.0) * M_PI * 2) * 15, jsSin((k / 6.0) * M_PI * 2) * 15});
  capPolygon(out, toRing(hex6), y + 0.11, PAVE, surfaceTag("granite"));
  for (int k = 0; k < 6; k++) {
    const double ax = hex6[k][0], az = hex6[k][1], bx = hex6[(k + 1) % 6][0], bz = hex6[(k + 1) % 6][1];
    out.quad({V3{ax, y, az}, V3{bx, y, bz}, V3{bx, y + 0.11, bz}, V3{ax, y + 0.11, az}}, {bz - az, 0, ax - bx}, UV, shade(PAVE, 0.8), 0);
  }
  prism(out, 0, 0, y + 0.11, y + 0.5, 6.4, 18, shade(PAVE, 1.05), surfaceTag("granite"));
  prism(out, 0, 0, y + 0.5, y + 0.52, 5.8, 18, hex("#7f8f92"));
  const double legs[4][2] = {{-4.2, -4.2}, {4.2, -4.2}, {-4.2, 4.2}, {4.2, 4.2}};
  for (const auto& xz : legs) {
    const double x = xz[0], z = xz[1];
    tagBlock(out, x - 0.16, x + 0.16, z - 0.16, z + 0.16, y + 0.1, y + 7.4, STEEL, surfaceTag("metal"));
    prism(out, x, z, y + 7.4, y + 8.4, 0.3, 8, shade(STEEL, 0.8), surfaceTag("metal"), 0.12);
  }
  for (int s : {-1, 1}) { strut(out, {-4.2, y + 7.2, s * 4.2}, {4.2, y + 7.2, s * 4.2}, 0.14, 0.22, STEEL); strut(out, {s * 4.2, y + 7.2, -4.2}, {s * 4.2, y + 7.2, 4.2}, 0.14, 0.22, STEEL); }
  out.quad({V3{-2.4, y + 5.4, -1.2}, V3{2.4, y + 5.4, -1.2}, V3{2.4, y + 7, 1.2}, V3{-2.4, y + 7, 1.2}}, {0, 0.83, -0.56}, UV, hex("#dbe6ea"), surfaceTag("metal"));
  const double vents[9][4] = {{-22, 28, 3.5, 3}, {-40, 5, 3, 2.5}, {14, -15, 8, 6}, {6, -22, 2.5, 2}, {38, 45, 8, 6}, {50, 25, 3, 3}, {-68, -60, 3, 3}, {-24, -90, 2.5, 2.5}, {20, 40, 2.5, 2.5}};
  for (const auto& v : vents) {  // atlantique.ts:84
    const Ring m = toRing(oblong(v[0], v[1], v[2], v[3], 37));
    capPolygon(out, m, y + 0.9, VENT, surfaceTag("metal"));
    for (int k = 0; k < 4; k++) { const P2 a = m[k], b = m[(k + 1) % 4]; out.quad({V3{a.x, y, a.z}, V3{b.x, y, b.z}, V3{b.x, y + 0.9, b.z}, V3{a.x, y + 0.9, a.z}}, {b.z - a.z, 0, a.x - b.x}, UV, shade(VENT, 0.8), surfaceTag("metal")); }
  }
  auto sail = [&](double e, double n) {  // atlantique.ts:90
    const double t = (127 * M_PI) / 180, ux = jsSin(t), uz = jsCos(t), vx = uz, vz = -ux;
    const Rgb W = hex("#f1efe8");
    for (double u : {-16.0, 0.0, 16.0}) {
      const double cx = e + ux * u, cz = n + uz * u;
      const V3 tip{cx, y + 9, cz};
      const double ab[4][2] = {{-8, -7}, {8, -7}, {8, 7}, {-8, 7}};
      V3 c[4];
      for (int k = 0; k < 4; k++) c[k] = V3{cx + ux * ab[k][0] + vx * ab[k][1], y + 3.6, cz + uz * ab[k][0] + vz * ab[k][1]};
      for (int k = 0; k < 4; k++) {
        const V3 a = c[k], b = c[(k + 1) % 4];
        const double mx = (a[0] + b[0]) / 2 - cx, mz = (a[2] + b[2]) / 2 - cz;
        out.quad({a, b, tip, tip}, {mx, 8, mz}, UV, W, 0);
      }
      for (const V3& p : c) tagBlock(out, p[0] - 0.08, p[0] + 0.08, p[2] - 0.08, p[2] + 0.08, y, y + 3.6, STEEL);
    }
  };
  sail(-95, -42);
  sail(-22, -95);
  res.woods = {{{50, -15}, {50, 42}, {96, 42}, {96, -15}}, {{-31, -47}, {23, -47}, {23, -78}, {-31, -78}}, {{-55, -31}, {-26, -31}, {-26, -5}, {-55, -5}}, {{0, 57}, {31, 57}, {31, 96}, {0, 96}}};
  return res;
}

// montparnasse.ts:19
inline std::optional<std::array<double, 2>> across(const Ring& r, double z) {
  std::vector<double> xs;
  for (size_t i = 0; i < r.size(); i++) {
    const P2 p = r[i], q = r[(i + 1) % r.size()];
    if ((p.z - z) * (q.z - z) < 0) xs.push_back(p.x + ((z - p.z) * (q.x - p.x)) / (q.z - p.z));
  }
  if (xs.size() >= 2) return std::array<double, 2>{minOf(xs), maxOf(xs)};
  return std::nullopt;
}

// ---------------------------------------------------------------- montparnasse.ts:41
inline void gareMontparnasse(MeshBuilder& out, const Fit&) {
  const double CONCRETE = surfaceTag("concrete");
  const Rgb concrete = hex("#b9b4aa");
  const Rgb dark = shade(concrete, 0.8);
  const Rgb glass{0.3, 0.4, 0.44};
  const Ring hall = MONTPARNASSE_PARTS().at("hall")[0].ring;
  const Ring deck = MONTPARNASSE_PARTS().at("deck")[0].ring;
  { TowerFace f; f.kind = FaceKind::curtain; f.wall = concrete; f.glass = glass; f.floor = 4.4; f.pitch = 2.4; f.material = "concrete"; faceBand(out, hall, 0, 13, f); }
  faceBand(out, hall, 13, 15.5, blankFace(concrete, "concrete"));
  capPolygon(out, hall, 15.5, hex("#8b8d8c"), CONCRETE);
  const ZAt zAt = frontOr(hall, -157);
  const double pyl[2] = {-42, 76};
  for (double x : pyl) {
    const double z = zAt(x);
    block(out, x - 5, x + 5, z - 2, z + 8, 0, 29, concrete);
    for (double f : {-3, -1, 1, 3}) block(out, x + f - 0.2, x + f + 0.2, z - 2.15, z - 2, 1, 28, dark);
  }
  {  // montparnasse.ts:60
    const double x0 = pyl[0] + 5, x1 = pyl[1] - 5, z = zAt((x0 + x1) / 2);
    const int n = 10;
    for (int k = 0; k < n; k++) {
      const double a0 = ((double)k / n) * M_PI, a1 = ((double)(k + 1) / n) * M_PI;
      const double y0 = 10 + jsSin(a0) * 5, y1 = 10 + jsSin(a1) * 5;
      const double z0 = z - 3 - jsCos(a0) * 3, z1 = z - 3 - jsCos(a1) * 3;
      out.quad({V3{x0, y0, z0}, V3{x1, y0, z0}, V3{x1, y1, z1}, V3{x0, y1, z1}}, {0, jsSin((a0 + a1) / 2), -jsCos((a0 + a1) / 2)}, UV, Rgb{0.55, 0.64, 0.68}, surfaceTag("glass"));
    }
    for (double x = x0; x <= x1 + 0.01; x += (x1 - x0) / 12) box(out, x, 10, z - 6, 0.12, 0.12, 0.12, dark, FIXED);
    {  // montparnasse.ts:71
      SignSpec sp; sp.type = "flat"; sp.text = "GARE MONTPARNASSE"; sp.h = 1.1; sp.face = "grotesque"; sp.colour = Rgb{0.93, 0.93, 0.9}; sp.tracking = 0.3; sp.lit = "self"; sp.w = x1 - x0 - 6;
      sign(out, sp, signPoint((x0 + x1) / 2, 8.4, z - 0.15, SIGN_PI));
    }
  }
  const double top = 18;  // montparnasse.ts:75
  faceBand(out, deck, top - 1.6, top + 1.1, blankFace(concrete, "concrete"));
  capPolygon(out, deck, top - 1.6, dark, CONCRETE);
  capPolygon(out, deck, top + 1.1, hex("#5a6f40"), CONCRETE);
  {  // montparnasse.ts:80
    const double th = ((39 - 180) * M_PI) / 180, c = jsCos(th), s = jsSin(th);
    auto toX = [&](double e, double n) { return (e - 23.2) * c - (n - 27.2) * s; };
    auto toZ = [&](double e, double n) { return (e - 23.2) * s + (n - 27.2) * c; };
    const JardinTop g = jardinAtlantiqueTop(top + 1.1);
    const MeshBuilder& m = g.mesh;
    const uint32_t base = (uint32_t)(out.positions.size() / 3);
    for (size_t i = 0; i < m.positions.size(); i += 3) {
      out.positions.insert(out.positions.end(), {toX(m.positions[i], m.positions[i + 2]), m.positions[i + 1], toZ(m.positions[i], m.positions[i + 2])});
      const double nx = m.normals[i], nz = m.normals[i + 2];
      out.normals.insert(out.normals.end(), {nx * c - nz * s, m.normals[i + 1], nx * s + nz * c});
    }
    for (double u : m.uvs) out.uvs.push_back(u);
    for (double col : m.colors) out.colors.push_back(col);
    for (auto i : m.indices) out.indices.push_back(base + i);
    for (const auto& w : g.woods) {
      DeckReq d;
      for (const EN& p : w) d.ring.push_back({toX(p[0], p[1]), toZ(p[0], p[1])});
      d.y = top + 1.1; d.hasKeepOff = true; d.keepOff = 1; d.hasSpacing = true; d.spacing = 8; d.hasForm = true; d.form = "pine"; d.formH[0] = 8; d.formH[1] = 15;
      out.decks.push_back(d);
    }
  }
  const std::vector<double> zs = zsOf(deck);  // montparnasse.ts:94
  const std::vector<Ring>& plats = MONTPARNASSE_SHED().platforms;
  for (double z = minOf(zs) + 6; z < maxOf(zs) - 4; z += 14) {
    for (const Ring& r : plats) {
      const auto iv = across(r, z);
      if (!iv || (*iv)[1] - (*iv)[0] < 3) continue;
      const double x = ((*iv)[0] + (*iv)[1]) / 2;
      block(out, x - 0.45, x + 0.45, z - 0.45, z + 0.45, 0.76, top - 1.6, concrete);
    }
    const auto iv = across(deck, z);
    if (iv) for (double x : {(*iv)[0] + 0.8, (*iv)[1] - 0.8}) block(out, x - 0.5, x + 0.5, z - 0.5, z + 0.5, 0, top - 1.6, concrete);
  }
  platforms(out, MONTPARNASSE_SHED());
}

}  // namespace stations_ts
}  // namespace geo
