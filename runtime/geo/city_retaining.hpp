// city_retaining.hpp — BUILDSTEPS-MAP job J8: City.buildSteps S14 (city.ts:5819-6230): the flat carriageways laid over draped ones (`flatroad:<surface>`), the retaining
// walls along streets raised off the ground, the trench walls of the open lids, and the `retaining:k` mesh with its depth copies `ground:occluder:retaining:k:g`
// (render/depth-copies.ts wallsFirst). Same names and order as the TS; yields dropped. Golden: tests/city_roads_test.cpp (config only-roads).
// TODO: `inCover` (landmark cover areas: always false on a fresh City, as in the tile-section golden).
#pragma once
#include "furniture_marks.hpp"
#include "low_walls.hpp"
#include "tune.hpp"
#include "city_roads.hpp"
#include "landmarks/models.hpp"  // surfaceTag
#include "sports.hpp"

namespace geo {

TUNE(bool, RW_SAYS, true);
TUNE(double, RW_PAVE_MOST, 0.8); TUNE(bool, RW_SEEK, true); constexpr double RW_SEEK_STEP = 4, RW_SEEK_CELLS = 1.5, RW_SEEK_MAX = 6, RW_FOOT_DH = 0.3, RW_FOOT_PAD = 0.1, RW_STEP_GRADE = 0.6;  // city.ts:7422

// ---- S8 (city.ts:4738-4790): the sports courts (render/sports.ts), draped raw: the flat part (surface, lines) in the road group, the nets and posts up in the walk group ----
// (COURT_FLAT_Y, splitFlat: city_helpers.hpp)
inline void buildCourts(City& c, TileBuild& T) {
  MeshBuilder courts, courtGlass; fine::fresh(courts);
  if (!c.off.count("courts")) if (const auto* l = c.courtsIn.find(T.k)) for (const PackedCourt& ct : *l) sports::court(courts, ct, &courtGlass);
  if (fine::collecting) fine::COURTS = fine::take(courts);   // (port) furniture_marks.hpp
  auto [courtFlat, courtUp] = splitFlat(courts, COURT_FLAT_Y);
  struct Part { MeshBuilder* b; int group; const char* name; };
  for (const Part& p : {Part{&courtFlat, GROUP::road, "courts"}, Part{&courtUp, GROUP::walk, "courtsUp"}}) {
    if (p.b->indices.size() / 3 == 0) continue;
    { auto d = c.terrain->drapeSteps(p.b->positions, true); while (d.step()) {} }
    T.push(std::string(p.name) + ":" + T.k, p.group, "cartoonStatic", std::move(*p.b));
  }
  if (courtGlass.indices.size() / 3 > 0) {
    { auto d = c.terrain->drapeSteps(courtGlass.positions, true); while (d.step()) {} }
    T.push("courtGlass:" + T.k, GROUP::walk, "courtGlass", std::move(courtGlass));
  }
}

inline void buildRetaining(City& c, TileBuild& T) {
  if (c.off.count("roads")) return;
  const std::string& k = T.k;
  Terrain& terr = *c.terrain;
  std::vector<const Flat*> pavedRings;
  if (const auto* l = c.areasIn.find(k)) for (const AreaIn& a : *l) if (a.kind == "paved") pavedRings.push_back(&a.ring);
  auto pavedHere = [&](double x, double z) {
    for (const Flat* rp : pavedRings) {
      const Flat& r = *rp;
      bool o = false;
      for (size_t i = 0, j = r.size() - 2; i < r.size(); j = i, i += 2)
        if ((r[i + 1] > z) != (r[j + 1] > z) && x < ((r[j] - r[i]) * (z - r[i + 1])) / (r[j + 1] - r[i + 1]) + r[i]) o = !o;
      if (o) return true;
    }
    return false;
  };
  MeshBuilder walls;
  const V3 stone{0.6, 0.57, 0.51}, cap{0.7, 0.67, 0.61}, TURF{0.17, 0.25, 0.12};
  OMap<std::string, MeshBuilder> flat; std::vector<flatways::Piece> laid;   // (port) where they lie, for what is drawn on them (low_walls.hpp)
  constexpr double FLAT_MIN = 0.6;
  const bool quays = c.profile->traits.quays;
  const std::array<V2, 4> UV{V2{0, 0}, V2{1, 0}, V2{1, 1}, V2{0, 1}};
  const auto says = [&](double what, double h0, double h1, double h2, double h3) { return RW_SAYS ? std::array<V2, 4>{V2{what, h0}, V2{what, h1}, V2{what, h2}, V2{what, h3}} : UV; }; const std::array<V2, 4> CUT = says(320, 1, 1, 1, 1);   // (port) what a face is, its height over the foot: shaders/quay.gdshaderinc
  const double ASHLAR = surfaceTag("ashlar"), CONCRETE_T = surfaceTag("concrete"), METAL_T = surfaceTag("metal");

  for (const PackedEdge* ep : T.groundEdges) {
    const PackedEdge& e = *ep;
    if (!e.heights || e.tunnel) continue;
    const std::vector<double>& H_ = *e.heights;
    const auto pts = pts2(e.points);
    const double half = (e.foot ? e.width / 2 : e.width / 2 + jsMax(e.walk, 0.6)) + 0.3;
    double sideDrop[2] = {0, 0};  // [side < 0 ? 0 : 1]
    for (size_t i = 1; i < pts.size(); i++) {
      const double l = jsHypot({pts[i].x - pts[i - 1].x, pts[i].z - pts[i - 1].z});
      if (l < 0.2) continue;
      const double ux = (pts[i].x - pts[i - 1].x) / l, uz = (pts[i].z - pts[i - 1].z) / l;
      for (int si = 0; si < 2; si++) {
        const double side = si == 0 ? -1 : 1;
        const double nx = -uz * side, nz = ux * side, r = half + 0.6;
        sideDrop[si] = jsMax(jsMax(sideDrop[si], H_[i - 1] - terr.rawHeightAt(pts[i - 1].x + nx * r, pts[i - 1].z + nz * r)),
                             H_[i] - terr.rawHeightAt(pts[i].x + nx * r, pts[i].z + nz * r));
      }
    }
    for (size_t i = 1; i < pts.size(); i++) {
      const CityPoint a = pts[i - 1], b = pts[i];
      const double l = jsHypot({b.x - a.x, b.z - a.z});
      if (l < 0.2) continue;
      const double ux = (b.x - a.x) / l, uz = (b.z - a.z) / l;
      if (!e.foot && e.width > 0) {
        const double ha = H_[i - 1], hb = H_[i], hw = e.width / 2, px = -uz, pz = ux;
        double off = 0;
        for (double sd : {-1.0, 1.0}) {
          const double g = terr.rawHeightAt(a.x + px * hw * sd, a.z + pz * hw * sd);
          off = jsMax(off, std::fabs(ha - g));
        }
        if (off >= FLAT_MIN) {
          MeshBuilder& out = flat.getOrAdd(drawnSurface(e)); laid.push_back({a.x, a.z, b.x, b.z, ha, hb, hw, 0});
          constexpr double LIFT = 0.04;
          const double nu = jsMax(1, jsRound((hw * 2) / 2)), nv = jsMax(1, jsRound(l / 2));
          auto at = [&](double u, double v) -> V3 {
            const double t = v / nv, y = ha + (hb - ha) * t + LIFT, sd = -1 + (2 * u) / nu;
            const double x = a.x + (b.x - a.x) * t + px * hw * sd, z = a.z + (b.z - a.z) * t + pz * hw * sd, g = terr.heightAt(x, z) + LIFT;
            return {x, BLEND_FROM < 100 && std::fabs(g - y) < BLEND_MOST ? g : y, z};      // (port) as the ground lies where another carriageway runs into this one (grade.hpp blend): held flat, the slab hung over it like a shelf
          };
          for (double u = 0; u < nu; u++)
            for (double v = 0; v < nv; v++) {
              if (BLEND_FROM < 100) { const V3 m = at(u + .5, v + .5); if (const auto g = c.gradeAt(m[0], m[2]); g && *g < m[1] - BLEND_MOST) continue; }      // (that part of it is another street's, far below)
              out.quad({at(u, v), at(u, v + 1), at(u + 1, v + 1), at(u + 1, v)}, {0, 1, 0}, {V2{0, 0}, V2{0, 1}, V2{1, 1}, V2{1, 0}}, {0.5, 0.5, 0.5}, 0); }
        }
      }
      for (int si = 0; si < 2; si++) {
        const double side = si == 0 ? -1 : 1;
        const double nx = -uz * side, nz = ux * side;
        const CityPoint ea{a.x + nx * half, a.z + nz * half}, eb{b.x + nx * half, b.z + nz * half};
        const double ha = H_[i - 1], hb = H_[i];
        const double ga = terr.rawHeightAt(ea.x + nx * 0.6, ea.z + nz * 0.6), gb = terr.rawHeightAt(eb.x + nx * 0.6, eb.z + nz * 0.6);
        const double drop = jsMax(ha - ga, hb - gb);
        if (sideDrop[si] < 0.6 || drop < 0.3) continue;
        if (quays && c.onOutline((ea.x + eb.x) / 2, (ea.z + eb.z) / 2)) continue;
        const V3 n{nx, 0, nz};
        auto q = [&](const CityPoint& p0, const CityPoint& p1, double y00, double y10, double y11, double y01, const V3& col, double tag, const V3& nn) {
          walls.quad({V3{p0.x, y00, p0.z}, V3{p1.x, y10, p1.z}, V3{p1.x, y11, p1.z}, V3{p0.x, y01, p0.z}}, nn, tag != ASHLAR ? UV : y11 - y10 > 1.0 || y01 - y00 > 1.0 ? says(200, -0.3, -0.3, y11 - y10 - 0.3, y01 - y00 - 0.3) : CUT, col, tag);
        };
        if (e.foot && e.kind != "steps") continue;
        if (e.kind == "steps" && e.park) continue;
        const bool parkBank = e.park && sideDrop[si] <= 3;
        const double parapet = !parkBank && sideDrop[si] > 1.5 ? 0.9 : 0.12;
        const V3& face = parkBank ? TURF : stone;
        const double faceTag = parkBank ? 0 : ASHLAR;
        const double span = jsHypot({eb.x - ea.x, eb.z - ea.z});
        const double pieces = jsMax(1, std::ceil(span / 1.5));
        auto P = [&](double t) { return CityPoint{ea.x + (eb.x - ea.x) * t, ea.z + (eb.z - ea.z) * t}; };
        auto H = [&](double t) { return ha + (hb - ha) * t; };
        auto Gr = [&](double t) { const CityPoint p = P(t); return terr.rawHeightAt(p.x + nx * 0.6, p.z + nz * 0.6); };
        const double seekStep = terr.stepAt(ea.x, ea.z);
        const double seek = RW_SEEK && seekStep <= RW_SEEK_STEP ? jsMin(RW_SEEK_MAX, seekStep * RW_SEEK_CELLS) : 0;
        auto footD = [&](double t) -> double {
          if (seek <= 0) return 0;
          const CityPoint p = P(t);
          const double far = terr.rawHeightAt(p.x + nx * (seek + 0.6), p.z + nz * (seek + 0.6)), top = H(t);
          for (double d = 0.25; d < seek; d += 0.25) if (terr.rawHeightAt(p.x + nx * d, p.z + nz * d) - far < RW_FOOT_DH)
            return (top - far) / d >= RW_STEP_GRADE ? jsMin(seek, d + RW_FOOT_PAD) : 0;
          return (top - terr.rawHeightAt(p.x + nx * seek, p.z + nz * seek)) / seek >= RW_STEP_GRADE ? seek : 0;
        };
        for (double j = 0; j < pieces; j++) {
          const double t0 = j / pieces, t1 = (j + 1) / pieces;
          const CityPoint pm = P((t0 + t1) / 2);
          const double ox = pm.x + nx * 0.6, oz = pm.z + nz * 0.6;
          if (c.gradeAt(ox, oz) || pavedHere(ox, oz) || (e.foot && c.inCover && c.inCover(ox, oz))) continue;  // city.ts:6010
          bool island = false;
          for (double kk : {1.5, 3.0, 4.0}) if (c.gradeAt(ox + nx * kk, oz + nz * kk)) { island = true; break; }
          if (island) continue;
          const double h0 = H(t0), h1 = H(t1);
          const double d0 = parkBank ? 0 : footD(t0), d1 = parkBank ? 0 : footD(t1);
          const CityPoint p0{P(t0).x + nx * d0, P(t0).z + nz * d0}, p1{P(t1).x + nx * d1, P(t1).z + nz * d1};
          if (d0 > 0 || d1 > 0) {
            const CityPoint k0 = P(t0), k1 = P(t1);
            walls.quad({V3{k0.x, h0 + 0.02, k0.z}, V3{k1.x, h1 + 0.02, k1.z}, V3{p1.x, h1 + 0.02, p1.z}, V3{p0.x, h0 + 0.02, p0.z}}, {0, 1, 0}, CUT, cap, ASHLAR);
          }
          if (parkBank) {
            const double run0 = jsMax(0.5, 2 * (h0 - Gr(t0))), run1 = jsMax(0.5, 2 * (h1 - Gr(t1)));
            const CityPoint f0{p0.x + nx * run0, p0.z + nz * run0}, f1{p1.x + nx * run1, p1.z + nz * run1};
            const double g0 = terr.rawHeightAt(f0.x, f0.z) - 0.15, g1 = terr.rawHeightAt(f1.x, f1.z) - 0.15;
            const V3 slope{nx * 0.45, 0.9, nz * 0.45};
            walls.quad({V3{f0.x, g0, f0.z}, V3{f1.x, g1, f1.z}, V3{p1.x, h1 + 0.02, p1.z}, V3{p0.x, h0 + 0.02, p0.z}}, slope, UV, face, faceTag);
            continue;
          }
          // (port, Paris) the parapet stands over the pavement beside it, not over the way's own profile, which lies up to half a metre higher: it was 1.3 m tall beside a person
          const auto down = [&](double t, double h) { if (!quays || parapet < .2 || RW_PAVE_MOST <= 0) return 0.; const CityPoint p = P(t); const double g = jsMax(terr.heightAt(p.x - nx * .9, p.z - nz * .9), terr.heightAt(p.x - nx * 1.8, p.z - nz * 1.8)); return h - g > RW_PAVE_MOST ? 0. : jsMax(0, h - g - .06); };
          const double q0 = h0 - down(t0, h0), q1 = h1 - down(t1, h1);
          q(p0, p1, terr.rawHeightAt(p0.x + nx * 0.6, p0.z + nz * 0.6) - 0.3, terr.rawHeightAt(p1.x + nx * 0.6, p1.z + nz * 0.6) - 0.3, q1 + parapet, q0 + parapet, face, faceTag, n);
          if (parapet > 0.2) {
            const CityPoint i0{p0.x - nx * 0.3, p0.z - nz * 0.3}, i1{p1.x - nx * 0.3, p1.z - nz * 0.3};
            q(i1, i0, q1, q0, q0 + parapet, q1 + parapet, stone, ASHLAR, {-nx, 0, -nz});
            walls.quad({V3{p0.x, q0 + parapet, p0.z}, V3{p1.x, q1 + parapet, p1.z}, V3{i1.x, q1 + parapet, i1.z}, V3{i0.x, q0 + parapet, i0.z}}, {0, 1, 0}, CUT, cap, ASHLAR);
          }
        }
      }
    }
  }

  // TRENCH WALLS (city.ts:6087)
  constexpr double TRENCH_MIN = 0.4, TRENCH_SCAN = 14, TRENCH_STEP = 0.5, TRENCH_MAX = 4.6, TRENCH_PARAPET = 0.4, TRENCH_RAIL = 1.1, TRENCH_RAIL_T = 0.05, TRENCH_POST_EVERY = 2;
  const V3 RAIL{0.16, 0.17, 0.18};
  constexpr double TRENCH_PARAPET_MIN = 1.2, TRENCH_T = 0.3, TRENCH_PIECE = 2, TRENCH_SMOOTH = 3;
  const V3 CONCRETE{0.5, 0.49, 0.47}, COPING{0.32, 0.3, 0.275};
  constexpr bool TRENCH_VERGE = true; constexpr double TRENCH_VERGE_IN = 0.15, TRENCH_VERGE_LIFT = 0.04;
  const V3 VERGE{0.42, 0.41, 0.4};
  constexpr bool TRENCH_HUG = true; constexpr double TRENCH_HUG_RISE = 0.3, TRENCH_HUG_STEP = 0.25, TRENCH_HUG_BACK = 0.25, TRENCH_HUG_MIN = 0.3, TRENCH_HUG_REACH = 8, TRENCH_HUG_OWN = 1.2;
  for (const PackedEdge* ep : T.groundEdges) {
    const PackedEdge& e = *ep;
    if (!e.trench || !e.heights) continue;
    const std::vector<double>& EH = *e.heights;
    const auto pts = pts2(e.points);
    const double half = e.width / 2 + jsMax(e.walk, 0.6) + 0.3;
    struct S { double x, z, nx, nz, h, top, w; bool brk; double s, off; bool hug; };
    for (double side : {-1.0, 1.0}) {
      std::vector<S> ss;
      double s0 = 0;
      for (size_t i = 1; i < pts.size(); i++) {
        const CityPoint a = pts[i - 1], b = pts[i];
        const double l = jsHypot({b.x - a.x, b.z - a.z});
        s0 += l;
        if (l < 0.2) continue;
        const double nx = (-(b.z - a.z) / l) * side, nz = ((b.x - a.x) / l) * side;
        const double pieces = jsMax(1, std::ceil(l / TRENCH_PIECE));
        for (double j = 0; j <= pieces; j++) {
          const double t = j / pieces;
          const double cx = a.x + (b.x - a.x) * t, cz = a.z + (b.z - a.z) * t;
          const double h = EH[i - 1] + (EH[i] - EH[i - 1]) * t;
          double off = half; bool hug = false;
          if (TRENCH_HUG) for (double d = e.width / 2; d < TRENCH_HUG_REACH; d += TRENCH_HUG_STEP) {
            const double qx = cx + nx * d, qz = cz + nz * d;
            if (terr.rawHeightAt(qx, qz) > h + TRENCH_HUG_RISE) { off = jsMax(e.width / 2 + TRENCH_HUG_MIN, d - TRENCH_HUG_BACK); hug = true; break; }
            if (d > e.width / 2 + TRENCH_HUG_OWN && terr.cut() && terr.cut()(qx, qz)) break;
          }
          const double x = cx + nx * off, z = cz + nz * off;
          double top = h, w = 0;
          const std::optional<double> lid = c.lidOver(x + nx, z + nz);
          if (lid) top = *lid;
          else for (double d = TRENCH_STEP; d <= TRENCH_SCAN; d += TRENCH_STEP) {
            const double qx = x + nx * d, qz = z + nz * d;
            const std::optional<double> st = c.gradeAt(qx, qz);
            if (st) {
              if (!(terr.cut() && terr.cut()(qx, qz)) && *st > top) { top = *st; w = d; }
              break;
            }
            const double g = terr.rawHeightAt(qx, qz);
            if (g > top + 0.05) { top = g; w = d; } else if (top - h >= TRENCH_MIN) break;
          }
          ss.push_back({x, z, nx, nz, h, jsMin(top, h + TRENCH_MAX), w, j == 0 && !ss.empty(), s0 - l + l * t, off, hug});
        }
      }
      const double L = ss.empty() ? 0 : ss.back().s;
      const std::optional<double>& to = e.trenchTo;
      const size_t N = ss.size();
      std::vector<double> rise0(N), mx(N), rise(N), wd(N);
      for (size_t kq = 0; kq < N; kq++) rise0[kq] = to && (*to >= 0 ? ss[kq].s > *to : L - ss[kq].s > -*to) ? 0 : jsMax(0, ss[kq].top - ss[kq].h);
      auto lo = [&](size_t kq) { return kq >= (size_t)TRENCH_SMOOTH ? kq - (size_t)TRENCH_SMOOTH : 0; };
      auto hi = [&](size_t kq) { return jsMin((double)N, (double)kq + TRENCH_SMOOTH + 1); };
      for (size_t kq = 0; kq < N; kq++) { double m = -INFINITY; for (size_t q2 = lo(kq); q2 < (size_t)hi(kq); q2++) m = jsMax(m, rise0[q2]); mx[kq] = m; }
      for (size_t kq = 0; kq < N; kq++) { double sum = 0; size_t cnt = 0; for (size_t q2 = lo(kq); q2 < (size_t)hi(kq); q2++) { sum += mx[q2]; cnt++; } rise[kq] = sum / cnt; }
      for (size_t kq = 0; kq < N; kq++) { double m = -INFINITY; for (size_t q2 = lo(kq); q2 < (size_t)hi(kq); q2++) m = jsMax(m, ss[q2].w); wd[kq] = m; }
      if (TRENCH_VERGE) for (size_t kq = 1; kq < N; kq++) {
        const S& p0 = ss[kq - 1]; const S& p1 = ss[kq];
        if (p1.brk || !p0.hug || !p1.hug || (to && (*to >= 0 ? p1.s > *to : L - p1.s > -*to))) continue;
        const double g0 = p0.off - e.width / 2 + TRENCH_VERGE_IN, g1 = p1.off - e.width / 2 + TRENCH_VERGE_IN;
        const CityPoint v0{p0.x - p0.nx * g0, p0.z - p0.nz * g0}, v1{p1.x - p1.nx * g1, p1.z - p1.nz * g1};
        walls.quad({V3{v0.x, p0.h + TRENCH_VERGE_LIFT, v0.z}, V3{v1.x, p1.h + TRENCH_VERGE_LIFT, v1.z}, V3{p1.x, p1.h + TRENCH_VERGE_LIFT, p1.z}, V3{p0.x, p0.h + TRENCH_VERGE_LIFT, p0.z}}, {0, 1, 0}, UV, VERGE, CONCRETE_T);
      }
      for (size_t kq = 1; kq < N; kq++) {
        const S& p0 = ss[kq - 1]; const S& p1 = ss[kq];
        if (p1.brk || jsMax(rise[kq - 1], rise[kq]) < TRENCH_MIN) continue;
        const double nx = p1.nx, nz = p1.nz;
        const double t0 = p0.h + rise[kq - 1], t1 = p1.h + rise[kq];
        const V3 inN{-nx, 0, -nz};
        walls.quad({V3{p1.x, p1.h - 0.3, p1.z}, V3{p0.x, p0.h - 0.3, p0.z}, V3{p0.x, t0, p0.z}, V3{p1.x, t1, p1.z}}, inN, says(380, 0, 0, 3, 3), CONCRETE, CONCRETE_T);
        if (quays && c.onOutline((p0.x + p1.x) / 2 + nx, (p0.z + p1.z) / 2 + nz)) continue;
        const double w0 = jsMax(TRENCH_T, wd[kq - 1]), w1 = jsMax(TRENCH_T, wd[kq]);
        const CityPoint f0{p0.x + p0.nx * w0, p0.z + p0.nz * w0}, f1{p1.x + nx * w1, p1.z + nz * w1};
        walls.quad({V3{p0.x, t0, p0.z}, V3{p1.x, t1, p1.z}, V3{f1.x, t1, f1.z}, V3{f0.x, t0, f0.z}}, {0, 1, 0}, says(320, 1, 1, 1, 1), COPING, CONCRETE_T);
        if (jsMin(rise[kq - 1], rise[kq]) >= TRENCH_PARAPET_MIN) {
          const double P = TRENCH_PARAPET;
          const CityPoint o0{p0.x + nx * TRENCH_T, p0.z + nz * TRENCH_T}, o1{p1.x + nx * TRENCH_T, p1.z + nz * TRENCH_T};
          walls.quad({V3{p1.x, t1, p1.z}, V3{p0.x, t0, p0.z}, V3{p0.x, t0 + P, p0.z}, V3{p1.x, t1 + P, p1.z}}, inN, says(380, 0, 0, 3, 3), CONCRETE, CONCRETE_T);
          walls.quad({V3{o0.x, t0, o0.z}, V3{o1.x, t1, o1.z}, V3{o1.x, t1 + P, o1.z}, V3{o0.x, t0 + P, o0.z}}, {nx, 0, nz}, says(380, 2, 2, 3, 3), CONCRETE, CONCRETE_T);
          walls.quad({V3{p0.x, t0 + P, p0.z}, V3{p1.x, t1 + P, p1.z}, V3{o1.x, t1 + P, o1.z}, V3{o0.x, t0 + P, o0.z}}, {0, 1, 0}, says(320, 1, 1, 1, 1), CONCRETE, CONCRETE_T);
          const double R = TRENCH_RAIL, rt = TRENCH_RAIL_T, cc = TRENCH_T / 2;
          const CityPoint m0{p0.x + nx * cc, p0.z + nz * cc}, m1{p1.x + nx * cc, p1.z + nz * cc};
          const double ux = p1.x - p0.x, uz = p1.z - p0.z, ulr = jsHypot({ux, uz}), ul = ulr != 0 ? ulr : 1;
          auto box = [&](double ax, double az, double bx, double bz, double y0a, double y0b, double y1a, double y1b, double hf) {
            const double ex = -(bz - az), ez = bx - ax, elr = jsHypot({ex, ez}), el = elr != 0 ? elr : 1, sx = (ex / el) * hf, sz = (ez / el) * hf;
            walls.quad({V3{ax + sx, y0a, az + sz}, V3{bx + sx, y0b, bz + sz}, V3{bx + sx, y1b, bz + sz}, V3{ax + sx, y1a, az + sz}}, {ex / el, 0, ez / el}, UV, RAIL, METAL_T);
            walls.quad({V3{bx - sx, y0b, bz - sz}, V3{ax - sx, y0a, az - sz}, V3{ax - sx, y1a, az - sz}, V3{bx - sx, y1b, bz - sz}}, {-ex / el, 0, -ez / el}, UV, RAIL, METAL_T);
            walls.quad({V3{ax - sx, y1a, az - sz}, V3{ax + sx, y1a, az + sz}, V3{bx + sx, y1b, bz + sz}, V3{bx - sx, y1b, bz - sz}}, {0, 1, 0}, UV, RAIL, METAL_T);
          };
          box(m0.x, m0.z, m1.x, m1.z, t0 + R - rt, t1 + R - rt, t0 + R, t1 + R, rt);
          if (std::floor(p0.s / TRENCH_POST_EVERY) != std::floor(p1.s / TRENCH_POST_EVERY)) {
            const double qx = m1.x - (ux / ul) * rt, qz = m1.z - (uz / ul) * rt;
            box(qx, qz, qx + (ux / ul) * rt * 2, qz + (uz / ul) * rt * 2, t1 + P, t1 + P, t1 + R, t1 + R, rt);
          }
        }
      }
    }
  }
  flatways::lay(k, std::move(laid));
  const std::string ground = pkgGround(c);
  for (auto& kv : flat) {
    if (kv.second.indices.size() / 3 == 0) continue;
    T.push("flatroad:" + kv.first + ":" + k, GROUP::walk, kv.first == ground ? "road:" + kv.first : "road:" + kv.first + ":layer:carriage", std::move(kv.second));
  }
  if (walls.indices.size() / 3 > 0) {
    // (wallsFirst: the mesh itself in the base group, and depth-only copies first in each later group)
    T.push("retaining:" + k, GROUP::base, "cartoonLandmark", walls);
    for (int g : {1, 2, 3}) T.push("ground:occluder:retaining:" + k + ":" + std::to_string(g), g, "occluder", walls);
  }
}

}  // namespace geo
