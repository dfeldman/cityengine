// landmarks/paris/batch3/grands.ts — the other seven grands magasins (galeriesLafayette lives in paris_galeries_lafayette.hpp, which this
// includes: vitrine, storeWall, storeBody, cupola are shared). `// grands.ts:N` tags. File-local names live in geo::grands_ts.
// sign() is the signs side channel (none in these seven but printemps' lettersAlong, which is real geometry).
#pragma once
#include "paris_galeries_lafayette.hpp"
#include "tower.hpp"

namespace geo {
namespace grands_ts {

inline const Rgb TEAL = hex("#2d5d5a"), MOSAIC_GOLD{0.74, 0.58, 0.24};  // grands.ts:131

struct RotundaOpts { Rgb panel, rib, stone; std::optional<double> attic, tall; };

// grands.ts:107 — a mosaic rotunda on a store's corner
inline void rotunda(MeshBuilder& out, double x, double z, double r, double eaves, const RotundaOpts& o) {
  const double tall = o.tall.value_or(r * 1.75);
  const double attic = o.attic.value_or(3.6);
  const Rgb trim = shade(o.stone, 1.05);
  const double a0 = -M_PI, a1 = M_PI;
  palaces::BandOpts b16; b16.segs = 16;
  palaces::BandOpts b2; b2.segs = 2;
  palaces::BandOpts b1; b1.segs = 1;
  palaces::bandRound(out, x, z, r, r, a0, a1, 0, eaves + attic, o.stone, b16);
  const int n = 10;
  for (int i = 0; i < n; i++) {
    const double a = ((double)i / n) * M_PI * 2;
    const double hw = 0.19;
    // grands.ts:116 — its tall windows between pilasters
    palaces::bandRound(out, x, z, r + 0.05, r + 0.05, a + 0.04, a + (M_PI * 2) / n - 0.3, 6, eaves - 3, GLASS, b2);
    prism(out, x + jsCos(a) * (r + 0.1), z + jsSin(a) * (r + 0.1), 6, eaves + 0.6, hw * 2, 5, trim, 0);
    palaces::bandRound(out, x, z, r + 0.04, r + 0.04, a + 0.04, a + (M_PI * 2) / n - 0.3, 0.25, 4.6, LIT, b2);
  }
  palaces::bandRound(out, x, z, r + 0.32, r + 0.32, a0, a1, eaves - 0.7, eaves + 0.2, trim, b16);
  palaces::capRound(out, x, z, r + 0.32, r + 0.32, a0, a1, eaves + 0.2, trim, true, 16);
  palaces::bandRound(out, x, z, r + 2, r + 2, a0, a1, 5.2, 5.6, IRON, b16);
  // grands.ts:125 — the attic's round windows
  for (int i = 0; i < n; i++) {
    const double a = (((double)i + 0.5) / n) * M_PI * 2;
    palaces::bandRound(out, x, z, r + 0.05, r + 0.05, a - 0.08, a + 0.08, eaves + 1, eaves + 2.6, GLASS, b1);
  }
  palaces::bandRound(out, x, z, r + 0.2, r + 0.2, a0, a1, eaves + attic - 0.35, eaves + attic + 0.1, trim, b16);
  palaces::capRound(out, x, z, r + 0.2, r + 0.2, a0, a1, eaves + attic + 0.1, trim, true, 16);
  // grands.ts:130 — the dome: an egg, ribbed in gold
  const double y0 = eaves + attic + 0.1;
  const int bands = 7;
  auto R = [&](double t) -> double { return r * 0.98 * jsMax(0.1, std::pow(jsCos((t * M_PI) / 2), 0.72) * (1 + 0.06 * jsSin(t * M_PI))); };
  const int sides = 16;
  for (int b = 0; b < bands; b++) {
    const double t0 = (double)b / bands, t1 = (double)(b + 1) / bands;
    prism(out, x, z, y0 + t0 * tall, y0 + t1 * tall, R(t0), sides, b % 3 == 2 ? shade(o.panel, 1.25) : o.panel, 0, R(t1), false);
  }
  for (int i = 0; i < 8; i++) {
    const double a = ((double)i / 8) * M_PI * 2, c = jsCos(a), s = jsSin(a), tx = -s * 0.17, tz = c * 0.17;
    for (int b = 0; b < bands; b++) {
      const double t0 = (double)b / bands, t1 = (double)(b + 1) / bands;
      const double r0 = R(t0) + 0.04, r1 = R(t1) + 0.04;
      out.quad({{V3{x + c * r0 - tx, y0 + t0 * tall, z + s * r0 - tz}, V3{x + c * r0 + tx, y0 + t0 * tall, z + s * r0 + tz},
                 V3{x + c * r1 + tx, y0 + t1 * tall, z + s * r1 + tz}, V3{x + c * r1 - tx, y0 + t1 * tall, z + s * r1 - tz}}},
               V3{c, 0.5, s}, UV, o.rib, surfaceTag("metal"));
    }
  }
  // grands.ts:145 — the belvedere lantern
  const double yl = y0 + tall;
  prism(out, x, z, yl - 0.1, yl + 1.9, r * 0.2, 8, o.stone, 0);
  for (int i = 0; i < 6; i++) block(out, x + jsCos(i) * r * 0.2 - 0.06, x + jsCos(i) * r * 0.2 + 0.06, z + jsSin(i) * r * 0.2 - 0.06, z + jsSin(i) * r * 0.2 + 0.06, yl, yl + 1.8, o.rib);
  prism(out, x, z, yl + 1.85, yl + 2.9, r * 0.27, 8, o.rib, surfaceTag("metal"), 0.12);
  prism(out, x, z, yl + 2.9, yl + 4.4, 0.08, 5, o.rib, surfaceTag("metal"), 0.03);
}

// grands.ts:177
inline const Ring PRINTEMPS_E = palaces::pts({-46.2, -8.7, -44.6, -14.9, -40.3, -17.5, 33.2, -32.9, 33.4, -31.4, 38.5, -31.6, 40.9, -29.6, 42.4, -24.5, 43.7, -24.6, 46.2, 25.4, 44.9, 29.3, 39, 32.9, -40.1, 30.6, -44.1, 26});
// grands.ts:213
inline const Ring PRINTEMPS_W = palaces::pts({-42.2, 15.8, -35.2, -3.5, -31.4, -8.2, 35.9, -21.9, 39.9, -19.9, 42.2, 15.2, 41.1, 15.8, 42, 19.4, 39.9, 21.7, -36, 20.3, -40.9, 19.2});
// grands.ts:289
inline const Ring SAUVAGE = palaces::pts({-47, -41, -43.4, -48.2, -6.1, -61.9, 1.4, -59.1, 10.6, -41.3, -41.5, -20.7});
inline const Ring JOURDAIN = palaces::pts({-41.5, -20.6, 10.6, -41.2, 47.1, 46.1, -18.7, 62});
inline const Ring COURT = palaces::pts({-4.2, 22.7, 1.1, 43.2, 26.3, 36, 17.3, 13.1});
inline const Rgb BLEU = hex("#1f4d53"), ENAMEL = hex("#a07c2c"), ENAMEL_W = hex("#a39f8d");
// grands.ts:350
inline const Ring RIVOLI = palaces::pts({-35.5, 15.1, -22.1, 11.7, -24.7, -12.5, -17.4, -14.6, -18.5, -20.9, 25.5, -30.2, 35.5, -3.8, 33.5, -3, 31.5, 2.4, -27.1, 30.7, -31.6, 28.6});

// grands.ts:327 — a bay of Jourdain's: the iron frame, its glass, the enamel panel over and the flower in it
inline void jourdainWall(const palaces::Wall& w, double eaves) {
  const palaces::Bays bays = palaces::baysOf(w.L, 5.6, 0.2);
  w.rect(0, w.L, 0, eaves, BLEU, 0.08);
  for (size_t i = 0; i < bays.mids.size(); i++) {
    const double m = bays.mids[i], step = bays.step;
    const double hw = step * 0.44;
    vitrine(w, m, hw, 4.6, (int)i);
    // grands.ts:333 — the shop's tall glass through three floors, iron bars across
    w.rect(m - hw, m + hw, 5.4, eaves - 4.6, hex("#4f6a72"), 0.12);
    for (double y = 8.7; y < eaves - 5; y += 3.4) w.rect(m - hw, m + hw, y - 0.14, y + 0.14, BLEU, 0.15);
    for (double t : {-0.33, 0.33}) w.rect(m + t * hw * 2 - 0.05, m + t * hw * 2 + 0.05, 5.4, eaves - 4.6, BLEU, 0.15);
    // grands.ts:336 — the enamel: a yellow panel, a white roundel, a flower
    w.rect(m - hw, m + hw, eaves - 4.2, eaves - 1, ENAMEL, 0.12);
    w.disc(m, eaves - 2.6, 0.8, ENAMEL_W, 0.14);
    w.disc(m, eaves - 2.6, 0.5, hex("#35684b"), 0.16);
    w.rect(m - hw, m + hw, 4.65, 5.3, ENAMEL, 0.12);
  }
  w.slab(0, w.L, eaves - 0.5, eaves + 0.5, 1.5, shade(BLEU, 1.1), 0);
  w.slab(0, w.L, 5.05, 5.35, 2.2, shade(BLEU, 0.9), 0);
}

}  // namespace grands_ts

// grands.ts:179 — LE PRINTEMPS's main store (Sedille, 1882-83): giant pilasters, four rotundas, two coupoles
inline void printempsMain(MeshBuilder& out, const Fit& fit) {
  using namespace grands_ts;
  palaces::fitted(out, fit, 46.2, 32.9, [&](MeshBuilder& q) {
    const double eaves = 25;
    StoreBodyOpts bo;
    bo.eaves = eaves; bo.bay = 7.2; bo.rise = 4.5; bo.inset = 3; bo.stone = std::string("#ada389");
    const palaces::Pal p = storeBody(q, PRINTEMPS_E, bo);
    const double H = eaves + 4.5;
    const double RC[4][2] = {{-37.8, 24.2}, {39, 26}, {-39.6, -11}, {36.8, -26.4}};
    for (const auto& c : RC) {
      RotundaOpts ro; ro.panel = TEAL; ro.rib = MOSAIC_GOLD; ro.stone = p.stone;
      rotunda(q, c[0], c[1], 6, eaves, ro);
    }
    // grands.ts:189 — the Coupoles and the square lantern, on the roof's own drum and terrace
    block(q, -35, 37, -11, 19, H - 0.6, H + 2.4, shade(p.stone, 0.88));
    const double CP[2][2] = {{-20.9, 5.8}, {22.5, 4}};
    for (const auto& c : CP) {
      const double x = c[0], z = c[1];
      prism(q, x, z, H + 2.4, H + 5.6, 14, 8, p.stone, 0, 13.6);
      cupola(q, x, z, 13.4, H + 5.5, 10.5, hex("#567e80"), hex("#262f33"), 16, 3);
    }
    block(q, -8, 10.5, -6, 14.5, H + 2.4, H + 5.6, shade(p.stone, 0.94));
    // grands.ts:200 — a pyramid in glass: four falls
    const double y = H + 5.6, cx = 1.25, cz = 4.25, hw = 9.2, hd = 10.2, ty = y + 7;
    const Rgb g = hex("#4f7176");
    q.quad({{V3{cx - hw, y, cz - hd}, V3{cx + hw, y, cz - hd}, V3{cx, ty, cz}, V3{cx, ty, cz}}}, V3{0, 0.8, -1}, UV, g, surfaceTag("glass"));
    q.quad({{V3{cx + hw, y, cz - hd}, V3{cx + hw, y, cz + hd}, V3{cx, ty, cz}, V3{cx, ty, cz}}}, V3{1, 0.8, 0}, UV, shade(g, 0.94), surfaceTag("glass"));
    q.quad({{V3{cx + hw, y, cz + hd}, V3{cx - hw, y, cz + hd}, V3{cx, ty, cz}, V3{cx, ty, cz}}}, V3{0, 0.8, 1}, UV, shade(g, 1.04), surfaceTag("glass"));
    q.quad({{V3{cx - hw, y, cz + hd}, V3{cx - hw, y, cz - hd}, V3{cx, ty, cz}, V3{cx, ty, cz}}}, V3{-1, 0.8, 0}, UV, shade(g, 0.97), surfaceTag("glass"));
    // grands.ts:206 — the statues on the Haussmann front's parapet, and the name
    const P2 a = PRINTEMPS_E[2], b = PRINTEMPS_E[3];
    for (int i = 1; i < 9; i++) {
      const double t = (double)i / 9;
      palaces::statue(q, a.x + (b.x - a.x) * t, a.z + (b.z - a.z) * t + 1, eaves + 0.2, 2.5, shade(p.stone, 1.06));
    }
    palaces::LetterOpts lo; lo.h = 1.2; lo.c = GILT; lo.wide = 0.72; lo.d = 0.17;
    palaces::lettersAlong(q, a, b, jsHypot({b.x - a.x, b.z - a.z}) / 2, 3.6, "PRINTEMPS", lo);
    // grands.ts:212 — the galleries over the Rue du Havre to the other store
    block(q, -66, -44, 13, 18, 8, 13, shade(p.stone, 0.95));
  });
}

// grands.ts:215 — the second store (Binet, 1907-10): small domed turrets, the rooftop restaurant
inline void printempsWest(MeshBuilder& out, const Fit& fit) {
  using namespace grands_ts;
  palaces::fitted(out, fit, 42.2, 21.9, [&](MeshBuilder& q) {
    const double eaves = 26;
    StoreBodyOpts bo;
    bo.eaves = eaves; bo.bay = 6.8; bo.rise = 2.2; bo.inset = 2.2; bo.stone = std::string("#ada389");
    const palaces::Pal p = storeBody(q, PRINTEMPS_W, bo);
    const double RC[4][2] = {{-38.5, 17.5}, {39.8, 19.5}, {-33.5, -5.5}, {37.4, -19}};
    for (const auto& c : RC) {
      RotundaOpts ro; ro.panel = TEAL; ro.rib = MOSAIC_GOLD; ro.stone = p.stone; ro.attic = 2.2;
      rotunda(q, c[0], c[1], 4.4, eaves, ro);
    }
    // grands.ts:221 — the rooftop, its long metal roof and the restaurant's umbrellas
    block(q, 5, 36, -13, 16, eaves + 2.2, eaves + 7, hex("#49535a"));
    const Rgb U = hex("#d6d0c0");
    for (int i = 0; i < 9; i++) {
      const double x = -28 + i * 3.6, z = -1 + ((i * 7) % 4) * 1.8;
      prism(q, x, z, eaves + 2.2, eaves + 4.6, 0.05, 4, IRON, 0);
      prism(q, x, z, eaves + 4.2, eaves + 5.2, 1.6, 8, U, 0, 0.1);
    }
    // grands.ts:228 — the roof garden at its west end
    block(q, -32, -20, 8, 15, eaves + 2.2, eaves + 2.8, hex("#4d6f3a"));
  });
}

// grands.ts:269 — L'Homme
inline void galeriesHomme(MeshBuilder& out, const Fit& fit) {
  using namespace grands_ts;
  StoreBodyOpts bo;
  bo.eaves = jsMin(fit.height != 0 ? fit.height : 30, 30); bo.bay = 7.6; bo.rise = 1; bo.inset = 1; bo.stone = std::string("#a0978a"); bo.arched = false; bo.marquise = hex("#27333a");
  storeBody(out, towerRing(fit), bo);
}
// grands.ts:273 — the Maison
inline void galeriesMaison(MeshBuilder& out, const Fit& fit) {
  using namespace grands_ts;
  StoreBodyOpts bo;
  bo.eaves = jsMin(fit.height != 0 ? fit.height : 24, 24); bo.bay = 6.4; bo.rise = 3.5; bo.inset = 2.4; bo.stone = std::string("#a39a85"); bo.arched = false; bo.marquise = hex("#27333a");
  storeBody(out, towerRing(fit), bo);
}
// grands.ts:277 — Printemps's narrow third store
inline void printempsNorth(MeshBuilder& out, const Fit& fit) {
  using namespace grands_ts;
  StoreBodyOpts bo;
  bo.eaves = jsMin(fit.height != 0 ? fit.height : 26, 26); bo.bay = 6.4; bo.rise = 2.4; bo.inset = 1.6; bo.stone = std::string("#a39a85"); bo.arched = false;
  storeBody(out, towerRing(fit), bo);
}

// grands.ts:296 — LA SAMARITAINE, from the Pont Neuf
inline void samaritaine(MeshBuilder& out, const Fit& fit) {
  using namespace grands_ts;
  palaces::fitted(out, fit, 47.1, 61.9, [&](MeshBuilder& q) {
    // grands.ts:298 — Jourdain's store: the iron frame
    const palaces::Pal p = palaces::palette("#c7bea8", "#50595e");
    const Ring ring = ccw(JOURDAIN);
    const double eaves = 21.5, rise = 8.5;
    palaces::Pal pj = p;
    pj.stone = BLEU;
    pj.trim = shade(BLEU, 1.15);
    palaces::ExtrudeOpts eo;
    eo.eaves = eaves; eo.bay = 6; eo.rise = rise; eo.inset = 7; eo.dormers = false;
    palaces::extrude(q, std::vector<Ring>{ring, COURT}, pj, eo);
    for (int i = 0; i < (int)ring.size(); i++) {
      const EdgeAt e = edgeAt(ring, i);
      if (std::abs(e.mid.z + 30) < 12 && e.L > 40) continue;
      jourdainWall(palaces::wallOn(q, e.a, e.b), eaves);
      // grands.ts:307 — the great signboard in enamel, along the top of the longest walls
      if (e.L > 60) {
        palaces::LetterOpts lo; lo.h = 2.6; lo.c = ENAMEL; lo.wide = 0.66; lo.th = 0.42; lo.d = 0.2;
        palaces::lettersAlong(q, e.a, e.b, e.L / 2, eaves - 7.6, "LA SAMARITAINE", lo);
      }
    }
    // grands.ts:311 — the atrium's glass, in the great roof
    capPolygon(q, COURT, eaves + rise + 0.2, hex("#7f9ea3"), surfaceTag("glass"));
    for (int i = 0; i < 4; i++) {
      const P2 a = COURT[i], b = COURT[(i + 1) % 4];
      strut(q, V3{a.x, eaves + rise + 0.35, a.z}, V3{b.x, eaves + rise + 0.35, b.z}, 0.4, 0.3, BLEU, 0, false);
    }
    // grands.ts:316 — the glass roof toward the quai: its sawtooth of panes
    const Rgb G = hex("#415a68"), Rr = hex("#a7b0b0");
    for (int k = 0; k < 5; k++) {
      const double u0 = (double)k / 5, u1 = (double)(k + 1) / 5;
      auto P = [&](double t, double s, double y) -> V3 {
        const double ax = -38 + (6 - -38) * t, az = -21 + (-38 - -21) * t;
        return V3{ax + s * 8.5, y, az + s * 22};
      };
      q.quad({{P(u0, 0, eaves + 1), P(u1, 0, eaves + 1), P(u1, 1, eaves + 4), P(u0, 1, eaves + 4)}}, V3{-0.3, 1, 0.1}, UV, G, surfaceTag("glass"));
      strut(q, P(u0, 0, eaves + 1.1), P(u0, 1, eaves + 4.1), 0.22, 0.14, Rr, 0, false);
    }
    // grands.ts:326 — Sauvage's block on the quai
    const Ring round = roundRing(ccw(SAUVAGE), 9, 3);
    TowerFace F;
    F.kind = FaceKind::fins; F.wall = hex("#b8ae96"); F.glass = hex("#3d4648"); F.pitch = 2.6; F.solid = 0.46; F.depth = 0.5; F.floor = 3.3; F.material = "ashlar";
    TowerSpec spec;
    spec.height = 37; spec.roof = hex("#80786a");
    BaseSpec base;
    base.height = 5.6;
    base.face.kind = FaceKind::punched; base.face.wall = hex("#a79f88"); base.face.glass = hex("#3a4446"); base.face.pitch = 5; base.face.solid = 0.3; base.face.floor = 5.6; base.face.material = "ashlar";
    base.canopy = BaseSpec::Canopy{2, hex("#3a4040")};
    spec.base = base;
    Tier t1; t1.to = 24; t1.face = F; t1.cornice = TierCornice{0.8, 0.7, hex("#c6bda6")};
    TowerFace F2 = F; F2.pitch = 3.2;
    Tier t2; t2.to = 27.5; t2.inset = 2.6; t2.face = F2;
    Tier t3; t3.to = 31; t3.inset = 2.6; t3.face = F2;
    Tier t4; t4.to = 34.5; t4.inset = 2.6; t4.face = F2;
    spec.tiers = {t1, t2, t3, t4};
    Crown crown; crown.kind = "parapet"; crown.height = 0.9; crown.colour = hex("#c6bda6");
    spec.crown = crown;
    Fit tf; tf.hx = 30; tf.hz = 30; tf.height = 34.5; tf.ring = round;
    tower(q, tf, spec);
    // grands.ts:343 — the parasols on the tiers, and the round pavilion on the roof the aerial has
    const Rgb U = hex("#c8c3b2");
    double cx = 0, cz = 0;
    for (const P2& s : SAUVAGE) { cx += s.x / SAUVAGE.size(); cz += s.z / SAUVAGE.size(); }
    const Ring inner = offsetRing(round, -1.6);
    for (size_t i = 0; i < inner.size(); i += 2) {
      const double x = inner[i].x, z = inner[i].z;
      prism(q, x, z, 24, 26.2, 0.05, 4, IRON, 0);
      prism(q, x, z, 25.9, 26.8, 1.5, 8, U, 0, 0.1);
    }
    prism(q, cx, cz + 1, 34.5, 37.8, 4.2, 14, hex("#b8ae96"), 0);
    prism(q, cx, cz + 1, 37.8, 38.7, 4.6, 14, hex("#6f6a60"), 0, 3.2);
  });
}

// grands.ts:355 — LA SAMARITAINE on the Rue de Rivoli (SANAA, 2021): a wave of glass
inline void samaritaineRivoli(MeshBuilder& out, const Fit& fit) {
  using namespace grands_ts;
  palaces::fitted(out, fit, 35.5, 30.7, [&](MeshBuilder& q) {
    const double H = 25.5;
    const palaces::Pal p = palaces::palette("#a89f8b", "#50595e");
    const Ring ring = ccw(RIVOLI);
    palaces::ExtrudeOpts eo;
    eo.eaves = H;
    eo.storeys = {palaces::Storey{0, 3.2, false, 0.3}, palaces::Storey{5, 2.2}, palaces::Storey{9, 2.2}, palaces::Storey{13, 2.2}, palaces::Storey{17, 2.2}, palaces::Storey{21, 2}};
    eo.bay = 4.2; eo.win = 2.8; eo.rise = 1.5; eo.inset = 1.2; eo.dormers = false;
    palaces::extrude(q, std::vector<Ring>{ring}, p, eo);
    // grands.ts:359 — the wave: from a (the west corner) to b along the Rivoli edge
    const P2 a{-27.1, 30.7}, b{33.5, 2.0};
    const double L = jsHypot({b.x - a.x, b.z - a.z});
    const double tx = (b.x - a.x) / L, tz = (b.z - a.z) / L, nx = -tz, nz = tx;
    const int N = 40;
    const double amp = 1.7, wave = 7.2;
    const Rgb G = hex("#5f7f8e"), W = hex("#b5b9b3");
    auto off = [&](double u) -> double { return 1.9 + jsSin((u / wave) * M_PI * 2) * amp; };
    auto P = [&](double u, double y) -> V3 { const double d = off(u); return V3{a.x + tx * u + nx * d, y, a.z + tz * u + nz * d}; };
    auto norm = [&](double u) -> V3 {
      const double dd = jsCos((u / wave) * M_PI * 2) * amp * ((M_PI * 2) / wave);
      const double l = jsHypot({1, dd});
      return V3{(nx - dd * tx) / l, 0, (nz - dd * tz) / l};
    };
    for (int i = 0; i < N; i++) {
      const double u0 = ((double)i / N) * L, u1 = ((double)(i + 1) / N) * L;
      const V3 nm = norm((u0 + u1) / 2);
      // grands.ts:375 — a tone by how the fold looks
      const double tone = 0.86 + 0.28 * (0.5 + 0.5 * jsSin(((((u0 + u1) / 2) / wave) * M_PI * 2) + 1));
      q.quad({{P(u0, 0.1), P(u1, 0.1), P(u1, H + 1), P(u0, H + 1)}}, nm, UV, shade(G, tone), surfaceTag("glass"));
      for (double y = 4.6; y <= H + 1; y += 3.45) {
        const V3 p0 = P(u0, y), p1 = P(u1, y);
        q.quad({{V3{p0[0] + nm[0] * 0.04, y - 0.1, p0[2] + nm[2] * 0.04}, V3{p1[0] + nm[0] * 0.04, y - 0.1, p1[2] + nm[2] * 0.04},
                 V3{p1[0] + nm[0] * 0.04, y + 0.1, p1[2] + nm[2] * 0.04}, V3{p0[0] + nm[0] * 0.04, y + 0.1, p0[2] + nm[2] * 0.04}}},
               nm, UV, W, 0);
      }
      // grands.ts:381 — the roof of the gap behind the wave
      const V3 a0 = P(u0, H + 1), a1 = P(u1, H + 1);
      q.quad({{a0, a1, V3{a.x + tx * u1, H + 1, a.z + tz * u1}, V3{a.x + tx * u0, H + 1, a.z + tz * u0}}}, V3{0, 1, 0}, UV, hex("#8c8d88"), 0);
    }
    // grands.ts:385 — the Samaritaine's own name, small, in its sans over the door
    palaces::LetterOpts lo; lo.h = 0.9; lo.c = hex("#d9dcd6"); lo.wide = 0.7; lo.tag = EMIT; lo.d = 0.05;
    palaces::lettersAlong(q, P2{b.x + nx * 3.8, b.z + nz * 3.8}, P2{a.x + nx * 3.8, a.z + nz * 3.8}, L / 2, 4.9, "SAMARITAINE", lo);
  });
}

}  // namespace geo
