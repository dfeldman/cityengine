// render/landmarks.ts — the fit and placement math of a landmark (not the Babylon scene work). Line-by-line, `// landmarks.ts:N`.
// Ported: inFrame :622, pointInRing :628, distanceToRing :638, fitFront :683, fitSnug :695, fitAt :711, fitTo :731,
// fitMinArea :749, fitAlong :762, groundedParts :800, convexHull :806, partsUnion :826, rectRing :1011, modelHeight :1018,
// and the body of placeSteps that turns an entry + footprint into {cx, cz, rotation, y, Fit} (:1572-1672) with the `shrink`
// (:1717) and `inward` (:1686) rings, plus worldPosition (the mesh transform :1795-1802).
// deckAbove/seaLevel (:1636) arrive as baseY = sea + deckAbove, folded in by the caller (godot/src/ground_port.h resolve).
// partsOutline :839. The `front: 'street'` lookup, `on` and court rings: ground_port.h resolve. Drape: landmarks_port.cpp.
// NOT ported (TODO): waterOnly, passages/cutDeckWays, dropCoincidentFaces, shadows, decks/plants/grounds bookkeeping, all Babylon meshes/materials.
#pragma once
#include <algorithm>
#include <limits>
#include "../package.hpp"
#include "parts.hpp"
#include "fit.hpp"

namespace geo {

// landmarks.ts:622
inline Ring inFrame(const Ring& ring, double cx, double cz, double rotation) {
  const double c = std::cos(rotation), sn = std::sin(rotation);
  Ring out;
  for (const P2& p : ring) out.push_back({(p.x - cx) * c - (p.z - cz) * sn, (p.x - cx) * sn + (p.z - cz) * c});
  return out;
}

// landmarks.ts:628
inline bool pointInRing(double x, double z, const Ring& ring) {
  bool inside = false;
  for (size_t i = 0, j = ring.size() - 1; i < ring.size(); j = i++) {
    const P2 a = ring[i], b = ring[j];
    if ((a.z > z) != (b.z > z) && x < ((b.x - a.x) * (z - a.z)) / (b.z - a.z) + a.x) inside = !inside;
  }
  return inside;
}

// landmarks.ts:638
inline double distanceToRing(double x, double z, const Ring& ring) {
  double best = std::numeric_limits<double>::infinity();
  for (size_t i = 0, j = ring.size() - 1; i < ring.size(); j = i++) {
    const P2 a = ring[j], b = ring[i];
    const double dx = b.x - a.x, dz = b.z - a.z;
    const double t = std::max(0.0, std::min(1.0, ((x - a.x) * dx + (z - a.z) * dz) / jsOr1(dx * dx + dz * dz)));
    best = std::min(best, jsHypot({x - a.x - dx * t, z - a.z - dz * t}));
  }
  return best;
}

struct FitBox { double cx, cz, rotation, hx, hz; };

// landmarks.ts:711 — bearing in degrees
inline FitBox fitAt(const Ring& ring, double bearing) {
  const double b = (bearing * M_PI) / 180;
  const double rotation = b + M_PI;
  const double rx = std::cos(rotation), rz = -std::sin(rotation), fx = std::sin(rotation), fz = std::cos(rotation);
  double x0 = INFINITY, x1 = -INFINITY, z0 = INFINITY, z1 = -INFINITY;
  for (const P2& p : ring) {
    const double u = p.x * rx + p.z * rz, v = p.x * fx + p.z * fz;
    x0 = std::min(x0, u); x1 = std::max(x1, u); z0 = std::min(z0, v); z1 = std::max(z1, v);
  }
  const double cu = (x0 + x1) / 2, cv = (z0 + z1) / 2;
  return {cu * rx + cv * fx, cu * rz + cv * fz, rotation, (x1 - x0) / 2, (z1 - z0) / 2};
}

// landmarks.ts:683
inline FitBox fitFront(const Ring& ring, double bearing) { return fitAt(ring, bearing); }

// landmarks.ts:695
inline FitBox fitSnug(const Ring& ring, double bearing) {
  const FitBox given = fitAt(ring, bearing);
  FitBox best = given;
  double worst = given.hx * given.hz;
  for (double d = -40; d <= 40; d += 0.5) {
    const FitBox f = fitAt(ring, bearing + d);
    worst = std::max(worst, f.hx * f.hz);
    if (f.hx * f.hz < best.hx * best.hz - 1e-6) best = f;
  }
  const bool round = worst < best.hx * best.hz * 1.04;
  return round ? given : best;
}

struct FitResult { Fit fit; double cx, cz, rotation; };

// landmarks.ts:762 — the box round a footprint on a given axis
inline FitResult fitAlong(const Ring& ring, double dir, double height) {
  const double ux = std::cos(dir), uz = std::sin(dir);
  double x0 = INFINITY, x1 = -INFINITY, z0 = INFINITY, z1 = -INFINITY;
  for (const P2& p : ring) {
    const double u = p.x * ux + p.z * uz, v = -p.x * uz + p.z * ux;
    x0 = std::min(x0, u); x1 = std::max(x1, u); z0 = std::min(z0, v); z1 = std::max(z1, v);
  }
  const double cu = (x0 + x1) / 2, cv = (z0 + z1) / 2;
  double rotation = -dir;
  if (std::sin(rotation) < 0) rotation += M_PI;
  Fit fit; fit.hx = (x1 - x0) / 2; fit.hz = (z1 - z0) / 2; fit.height = height;
  return {fit, cu * ux - cv * uz, cu * uz + cv * ux, rotation};
}

// landmarks.ts:731
inline FitResult fitTo(const Ring& ring, double height) {
  double best = 0, dir = 0;
  for (size_t i = 0; i < ring.size(); i++) {
    const P2 a = ring[i], c = ring[(i + 1) % ring.size()];
    const double len = jsHypot({c.x - a.x, c.z - a.z});
    if (len > best) { best = len; dir = std::atan2(c.z - a.z, c.x - a.x); }
  }
  return fitAlong(ring, dir, height);
}

// landmarks.ts:749 — minimum-area box round a hull
inline FitResult fitMinArea(const Ring& hull, double height) {
  bool have = false;
  FitResult best{};
  for (size_t i = 0; i < hull.size(); i++) {
    const P2 a = hull[i], c = hull[(i + 1) % hull.size()];
    if (jsHypot({c.x - a.x, c.z - a.z}) < 1e-6) continue;
    const FitResult f = fitAlong(hull, std::atan2(c.z - a.z, c.x - a.x), height);
    if (!have || f.fit.hx * f.fit.hz < best.fit.hx * best.fit.hz - 1e-9) { best = f; have = true; }
  }
  return have ? best : fitTo(hull, height);
}

// landmarks.ts:795 PartLike: ring is flat x,z pairs (package.ts unpackPoints)
struct PartLike { std::vector<double> ring; std::optional<double> height, minHeight; };
// (the same function as geo::unpackPoints in package.hpp; this wrapper only converts XZ -> P2)
inline Ring unpackPointsRing(const std::vector<double>& f) {
  Ring r;
  for (const XZ& q : unpackPoints(f)) r.push_back({q.x, q.z});
  return r;
}

// landmarks.ts:800
inline std::vector<PartLike> groundedParts(const std::vector<PartLike>& parts) {
  std::vector<PartLike> g;
  for (const PartLike& p : parts) if ((p.minHeight ? *p.minHeight : 0) < 2) g.push_back(p);
  return g.empty() ? parts : g;
}

// landmarks.ts:806 (a different function from city.ts convexHull in city_helpers.hpp) — Andrew's monotone chain
namespace landmarks_ts {
inline Ring convexHull(const Ring& pts) {
  if (pts.size() < 3) return pts;
  Ring p = pts;
  std::stable_sort(p.begin(), p.end(), [](const P2& a, const P2& b) { return a.x != b.x ? a.x < b.x : a.z < b.z; });
  auto cross = [](const P2& o, const P2& a, const P2& b) { return (a.x - o.x) * (b.z - o.z) - (a.z - o.z) * (b.x - o.x); };
  Ring lower, upper;
  for (const P2& q : p) {
    while (lower.size() >= 2 && cross(lower[lower.size() - 2], lower.back(), q) <= 0) lower.pop_back();
    lower.push_back(q);
  }
  for (int i = (int)p.size() - 1; i >= 0; i--) {
    while (upper.size() >= 2 && cross(upper[upper.size() - 2], upper.back(), p[i]) <= 0) upper.pop_back();
    upper.push_back(p[i]);
  }
  lower.pop_back(); upper.pop_back();
  lower.insert(lower.end(), upper.begin(), upper.end());
  return lower;
}
}  // namespace landmarks_ts

struct PartsUnion { Ring hull; double height; };
// landmarks.ts:826 — nullopt where the TS returns null
inline std::optional<PartsUnion> partsUnion(const std::vector<PartLike>& parts) {
  if (parts.empty()) return std::nullopt;
  Ring pts;
  for (const PartLike& p : groundedParts(parts)) { const Ring r = unpackPointsRing(p.ring); pts.insert(pts.end(), r.begin(), r.end()); }
  const Ring hull = landmarks_ts::convexHull(pts);
  if (hull.size() < 3) return std::nullopt;
  double h = -INFINITY;
  for (const PartLike& p : parts) h = std::max(h, p.height ? *p.height : 0.0);
  return PartsUnion{hull, h};
}

// landmarks.ts:839 — the outline of the grounded parts together, traced on a grid of 0.5 m and brought back to corners; nullopt where the TS returns null
inline std::optional<Ring> partsOutline(const std::vector<PartLike>& parts) {
  std::vector<Ring> rings;
  for (const PartLike& p : groundedParts(parts)) rings.push_back(unpackPointsRing(p.ring));
  if (rings.empty()) return std::nullopt;
  const double C = 0.5;   // m: the grid
  double x0 = INFINITY, x1 = -INFINITY, z0 = INFINITY, z1 = -INFINITY;
  for (const Ring& r : rings) for (const P2& q : r) { x0 = std::min(x0, q.x); x1 = std::max(x1, q.x); z0 = std::min(z0, q.z); z1 = std::max(z1, q.z); }
  const double wide = std::ceil((x1 - x0) / C) + 2, deep = std::ceil((z1 - z0) / C) + 2;
  if (!(wide * deep <= 4e6)) return std::nullopt;
  const int nx = (int)wide, nz = (int)deep;
  const double ox = x0 - C, oz = z0 - C;
  std::vector<uint8_t> fill((size_t)nx * nz);
  for (int j = 0; j < nz; j++) for (int i = 0; i < nx; i++) for (const Ring& r : rings) if (pointInRing(ox + (i + 0.5) * C, oz + (j + 0.5) * C, r)) { fill[(size_t)j * nx + i] = 1; break; }
  const auto at = [&](int i, int j) { return i >= 0 && j >= 0 && i < nx && j < nz && fill[(size_t)j * nx + i]; };
  // every boundary edge, directed with the filled cell on its left; the starts are kept in the order they came, as a JS Map keeps them
  std::map<int, std::vector<int>> next;
  std::vector<int> order;
  const auto key = [&](int i, int j) { return j * (nx + 1) + i; };
  const auto add = [&](int a, int b) { auto& l = next[a]; if (l.empty()) order.push_back(a); l.push_back(b); };
  for (int j = 0; j < nz; j++) for (int i = 0; i < nx; i++) {
    if (!at(i, j)) continue;
    if (!at(i, j - 1)) add(key(i, j), key(i + 1, j));
    if (!at(i + 1, j)) add(key(i + 1, j), key(i + 1, j + 1));
    if (!at(i, j + 1)) add(key(i + 1, j + 1), key(i, j + 1));
    if (!at(i - 1, j)) add(key(i, j + 1), key(i, j));
  }
  // linked into loops: the longest is the outer boundary of the largest piece
  std::vector<int> best;
  for (const int start : order) while (next.count(start)) {
    std::vector<int> loop;
    int k = start;
    for (auto it = next.find(k); it != next.end(); it = next.find(k)) {
      const int n = it->second.back(); it->second.pop_back();
      if (it->second.empty()) next.erase(it);
      loop.push_back(k);
      k = n;
      if (k == start) break;
    }
    if (loop.size() > best.size()) best = loop;
  }
  if (best.size() < 4) return std::nullopt;
  std::vector<P2> pts;
  for (const int v : best) pts.push_back({ox + (v % (nx + 1)) * C, oz + (v / (nx + 1)) * C});
  // back to corners: Douglas-Peucker on the closed loop, split at its two farthest-apart points
  const double TOL = C * 1.2;
  const std::function<void(const std::vector<P2>&, size_t, size_t, Ring&)> corners = [&](const std::vector<P2>& p, size_t from, size_t to, Ring& out) {   // (all but the last)
    const P2 a = p[from], b = p[to];
    double L = jsHypot({b.x - a.x, b.z - a.z}); if (L == 0) L = 1e-9;
    double far = 0; size_t mid = from;
    for (size_t i = from + 1; i < to; i++) { const double d = std::fabs((b.x - a.x) * (a.z - p[i].z) - (a.x - p[i].x) * (b.z - a.z)) / L; if (d > far) { far = d; mid = i; } }
    if (far <= TOL) { out.push_back(a); return; }
    corners(p, from, mid, out); corners(p, mid, to, out);
  };
  size_t half = 0; double most = -1;
  for (size_t i = 1; i < pts.size(); i++) { const double d = jsHypot({pts[i].x - pts[0].x, pts[i].z - pts[0].z}); if (d > most) { most = d; half = i; } }
  pts.push_back(pts[0]);
  Ring out;
  corners(pts, 0, half, out); corners(pts, half, pts.size() - 1, out);
  return out.size() >= 3 ? std::optional<Ring>(out) : std::nullopt;
}

// landmarks.ts:1011 — A rectangle footprint for a standalone model, rotated like the model.
inline Ring rectRing(double cx, double cz, double hx, double hz, double rotation) {
  const double c = std::cos(rotation), s = std::sin(rotation);
  const double corners[4][2] = {{-hx, -hz}, {hx, -hz}, {hx, hz}, {-hx, hz}};
  Ring r;
  for (auto& q : corners) r.push_back({cx + q[0] * c + q[1] * s, cz - q[0] * s + q[1] * c});
  return r;
}

// landmarks.ts:1018 — How tall a built model is: its highest vertex.
inline double modelHeight(const MeshBuilder& mb) {
  double top = 0;
  for (size_t i = 1; i < mb.positions.size(); i += 3) top = std::max(top, mb.positions[i]);
  return top;
}

// landmarks.ts:1717 (inside placeSteps) — every footprint corner 5 cm in along its bisector, a sharp corner a little less
inline Ring shrinkRing(const Ring& r) {
  double area = 0;
  for (size_t i = 0; i < r.size(); i++) { const size_t j = (i + 1) % r.size(); area += r[i].x * r[j].z - r[j].x * r[i].z; }
  const double sgn = area > 0 ? 1 : -1;
  auto nrm = [&](size_t i) -> std::array<double, 2> {
    const size_t j = (i + 1) % r.size();
    const double dx = r[j].x - r[i].x, dz = r[j].z - r[i].z, L = jsOr1(jsHypot({dx, dz}));
    return {(-dz / L) * sgn, (dx / L) * sgn};
  };
  Ring out;
  for (size_t i = 0; i < r.size(); i++) {
    const auto n0 = nrm((i + r.size() - 1) % r.size()), n1 = nrm(i);
    const double mx = n0[0] + n1[0], mz = n0[1] + n1[1], m = jsHypot({mx, mz});
    if (m < 0.2) { out.push_back(r[i]); continue; }
    const double cosHalf = m / 2;
    const double d = std::min(0.15, 0.05 / std::max(cosHalf, 0.33));
    out.push_back({r[i].x + (mx / m) * d, r[i].z + (mz / m) * d});
  }
  return out;
}

// landmarks.ts:1686 (inside placeSteps) — the footprint drawn in by d all round, folded short edges collapsed
inline Ring inwardRing(Ring r, double d) {
  double a = 0;
  for (size_t i = 0; i < r.size(); i++) { const size_t j = (i + 1) % r.size(); a += r[i].x * r[j].z - r[j].x * r[i].z; }
  Ring o = offsetRing(r, a > 0 ? -d : d);
  if (o.size() != r.size()) return o;
  for (int pass = 0; pass < 4; pass++) {
    bool fixed = false;
    Ring out;
    for (size_t i = 0; i < o.size(); i++) {
      const size_t j = (i + 1) % o.size();
      const double rx = r[j].x - r[i].x, rz = r[j].z - r[i].z;
      const double ox = o[j].x - o[i].x, oz = o[j].z - o[i].z;
      if (rx * ox + rz * oz < 0 && j != 0) {
        out.push_back({(o[i].x + o[j].x) / 2, (o[i].z + o[j].z) / 2});
        i++;
        fixed = true;
      } else out.push_back(o[i]);
    }
    if (!fixed || out.size() < 3) break;
    Ring rr;
    for (size_t i = 0, k = 0; i < r.size() && k < out.size(); i++, k++) {
      const size_t j = (i + 1) % r.size();
      const double ox = o[j].x - o[i].x, oz = o[j].z - o[i].z;
      if ((r[j].x - r[i].x) * ox + (r[j].z - r[i].z) * oz < 0 && j != 0) { rr.push_back({(r[i].x + r[j].x) / 2, (r[i].z + r[j].z) / 2}); i++; }
      else rr.push_back(r[i]);
    }
    o = out;
    r = rr;
  }
  return o;
}

// ---- placement: manifest entry + footprint -> transform and Fit (landmarks.ts:1572-1672) ----
struct EntryPlace {                                   // the manifest fields placement reads (LandmarkEntry)
  std::optional<double> front;                        // numeric bearing (degrees); 'street' is resolved by the caller
  bool exactFront = false;
  std::optional<double> rotateDeg;
  std::optional<std::array<double, 2>> size;
  std::optional<double> height;                       // e.height
  V3 offset{0, 0, 0};
  double scale = 1;
  std::optional<double> inset;                        // "inset": 0 keeps the fit, a number draws it in
  std::optional<double> baseY;
  std::vector<double> bare;                           // world bearings (degrees)
};
struct PlaceInput {
  std::optional<Ring> ring;                           // a building's ring (or a union hull), city frame; nullopt = lat/lon entry
  bool isUnion = false;
  double buildingHeight = 30;                         // building.height / union.height, used when e.height is absent
  std::optional<std::vector<Ring>> holes;             // the building's courtyards (not for unions)
  double pointX = 0, pointZ = 0;                      // lat/lon entry's projected position
  bool atPoint = false;                               // lat/lon AND size
};
struct Placement { double cx, cz, rotation, y, ox, oy, oz, scale; Fit fit, built; Ring under; };

inline Placement placeLandmark(const EntryPlace& e, const PlaceInput& in, const std::function<double(double, double)>& heightAt) {
  const double height = e.height ? *e.height : in.buildingHeight;
  double cx = 0, cz = 0;
  double rotation = ((e.rotateDeg ? *e.rotateDeg : 0) * M_PI) / 180;
  Fit fit;
  fit.hx = (e.size ? (*e.size)[0] : 20) / 2; fit.hz = (e.size ? (*e.size)[1] : 20) / 2; fit.height = height;
  std::optional<Ring> ring;
  if (in.ring && !in.atPoint) {
    ring = *in.ring;
    if (e.front) {
      const FitBox f = e.exactFront ? fitFront(*ring, *e.front) : fitSnug(*ring, *e.front);
      cx = f.cx; cz = f.cz; rotation = f.rotation;
      fit.hx = f.hx; fit.hz = f.hz; fit.height = height; fit.ring = inFrame(*ring, f.cx, f.cz, rotation);
    } else {
      const FitResult f = in.isUnion ? fitMinArea(*ring, height) : fitTo(*ring, height);
      cx = f.cx; cz = f.cz; fit = f.fit;
      if (!e.rotateDeg) rotation = f.rotation;
      fit.ring = inFrame(*ring, f.cx, f.cz, rotation);
    }
  } else {
    cx = in.pointX; cz = in.pointZ;
    if (e.front) rotation = ((*e.front + 180) * M_PI) / 180;
  }
  if (in.holes && !in.holes->empty() && !in.isUnion) {
    std::vector<Ring> hs;
    for (const Ring& h : *in.holes) hs.push_back(inFrame(h, cx, cz, rotation));
    fit.holes = hs;
  }
  const double ox = e.offset[0], oy = e.offset[1], oz = e.offset[2];
  const Ring under = ring ? *ring : rectRing(cx, cz, fit.hx, fit.hz, rotation);
  double y;
  if (e.baseY) y = *e.baseY + oy;
  else {
    double m = std::numeric_limits<double>::infinity();
    for (const P2& q : under) m = std::min(m, heightAt(q.x, q.z));
    y = std::min(m, heightAt(cx, cz)) - 0.5 + oy;
  }
  fit.grade = heightAt(cx - fit.hz * std::sin(rotation), cz - fit.hz * std::cos(rotation)) - y;
  fit.groundAt = [=](double lx, double lz) { return heightAt(cx + lx * std::cos(rotation) + lz * std::sin(rotation), cz - lx * std::sin(rotation) + lz * std::cos(rotation)) - y; };
  fit.baseY = y;
  fit.toLocal = [=](double wx, double wz) {
    const double dx = wx - cx - ox, dz = wz - cz - oz;
    return P2{dx * std::cos(rotation) - dz * std::sin(rotation), dx * std::sin(rotation) + dz * std::cos(rotation)};
  };
  if (!e.bare.empty()) {
    std::vector<P2> bare;
    for (double b : e.bare) {
      const double wx = std::sin((b * M_PI) / 180), wz = std::cos((b * M_PI) / 180);
      bare.push_back({wx * std::cos(rotation) - wz * std::sin(rotation), wx * std::sin(rotation) + wz * std::cos(rotation)});
    }
    fit.bare = bare;
  }
  Fit built = fit;
  if (e.inset && *e.inset == 0) {}
  else if (e.inset) { built.hx = fit.hx - *e.inset; built.hz = fit.hz - *e.inset; if (fit.ring) built.ring = inwardRing(*fit.ring, *e.inset); else built.ring.reset(); }
  else if (ring && !in.atPoint && fit.ring) { built.hx = fit.hx - 0.05; built.hz = fit.hz - 0.05; built.ring = shrinkRing(*fit.ring); }
  return {cx, cz, rotation, y, ox, oy, oz, e.scale, fit, built, under};
}

// landmarks.ts:1795 — a model vertex (px, py, pz) in world metres (mesh.position, rotation.y, uniform scaling)
inline V3 worldPosition(const Placement& p, double px, double py, double pz) {
  const double cr = std::cos(p.rotation), sr = std::sin(p.rotation);
  return {p.cx + p.ox + (px * cr + pz * sr) * p.scale, p.y + py * p.scale, p.cz + p.oz + (-px * sr + pz * cr) * p.scale};
}

}  // namespace geo
