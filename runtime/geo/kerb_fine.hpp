// kerb_fine.hpp — PORT-ONLY: what people leave at the kerb and at the foot of the walls (KERB + k): wheeled bins, bin bags, tied cardboard, a mattress, an old armchair, a bicycle without its front wheel,
// a van with its rear doors open, a hand truck with boxes, crates. Foot at y = 0. Who stands where: geo/kerb_life.hpp. Included by furniture_fine.hpp after works_fine.hpp. All ours.
#pragma once
namespace geo { namespace fine { namespace kerb {
enum { CART = 0, CART_OPEN, BIN_LIDDED, BIN_LIDDED_OPEN, SACK_BLACK, SACK_BLACK2, SACK_CLEAR, CARD, CARTON, MATTRESS, SEAT, NOWHEEL, VAN, TROLLEY, CRATES, TOPPING, N };
inline const char* const NAME[N] = {"kerb cart", "kerb cart open", "kerb bin lidded", "kerb bin lidded open", "kerb bag black", "kerb bag black 2", "kerb bag clear", "kerb cardboard", "kerb carton", "kerb mattress", "kerb armchair", "kerb bike without wheel", "kerb van", "kerb hand truck", "kerb crates", "kerb bin topping"};
/** a tied plastic bag: rings with folds, slumped, a knot */
inline void sack(Piece& m, P3 o, double R, double H, int seed, Mat q, bool knot = true) {
  const int n = m.near() ? 14 : 6; static const double Y[7] = {0, .10, .32, .58, .80, .93, 1.0}, W[7] = {.80, .97, 1.0, .86, .55, .22, .06}; std::vector<int> js = m.near() ? std::vector<int>{0, 1, 2, 3, 4, 5, 6} : std::vector<int>{0, 2, 4, 6};
  const auto at = [&](int j, int s) { const double a = 2 * M_PI * (s % n) / n, y = Y[j], up = std::max(0., y - .45); const double f = 1 + .10 * std::sin(a * 2 + seed) + (.05 + .10 * up) * std::sin(a * 5 + seed * 1.7 + y * 3) + (m.near() ? .06 * std::sin(a * 7 - seed + y * 9) : 0); return o + P3{std::cos(a) * R * W[j] * f + .08 * R * std::sin(seed * 2.1) * y, y * H, std::sin(a) * R * W[j] * f * .92 + .10 * R * std::cos(seed * 1.3) * y}; };
  const uint32_t b = (uint32_t)m.v.size(); const int rows = (int)js.size(); for (int j = 0; j < rows; j++) for (int s = 0; s <= n; s++) { const P3 p = at(js[j], s), t = at(js[j], (s + 1) % n) - at(js[j], (s + n - 1) % n), u = at(js[std::min(j + 1, rows - 1)], s) - at(js[std::max(j - 1, 0)], s); P3 k = unit(cross(u, t)); const P3 out = p - (o + P3{0, H * .4, 0}); if (dot(k, out) < 0) k = k * -1.; m.put(p, k, q); }
  for (int j = 0; j + 1 < rows; j++) for (int s = 0; s < n; s++) { const uint32_t a = b + (uint32_t)(j * (n + 1) + s), c = a + (uint32_t)n + 1; m.i.insert(m.i.end(), {a, c, a + 1, a + 1, c, c + 1}); }
  if (knot && m.near()) { const P3 t = at(6, 0); m.lathe({t.x - R * .05, t.y - .01, t.z}, {.15, 1, .1}, {{0, .020}, {.03, .013}, {.08, .050}, {.10, .030}}, 7, q); }
}
/** a wheeled bin, front at +z, the handle and wheels behind */
inline void cart(Piece& m, bool lidded, bool open) {
  const Mat b = m.look(TINT), l = m.look(TINT2), k = m.look(PLASTIC, .035, .035, .037), g = m.look(PLASTIC, .30, .30, .30); const double hx = lidded ? .285 : .30, hz = lidded ? .33 : .35, h = lidded ? 1.0 : .98;
  if (m.near()) m.cabinet({0, 0, 0}, hx, hz, .07, {{.05, .075}, {.10, .065}, {h - .07, .006}, {h - .06, -.018}, {h - .015, -.018}}, b, true, 3); else m.cabinet({0, 0, 0}, hx, hz, .05, {{.05, .07}, {h, 0}}, b, false, 1);
  const size_t k0 = m.v.size(); (void)k0;
  if (open) { const P3 hinge{0, h, -hz}; const double a = 62 * M_PI / 180; const P3 Z{0, std::sin(a), std::cos(a)}; m.block(hinge + Z * hz + P3{0, .02, 0}, {1, 0, 0}, unit(cross(Z, P3{1, 0, 0})), hx + .012, .022, hz + .02, .010, l); const Mat s = m.look(PLASTIC, .62, .62, .60), d = m.look(PLASTIC, .03, .03, .032); sack(m, {-.03, h - .10, .06}, .25, .40, 3, s); if (m.near()) sack(m, {.13, h - .10, -.08}, .20, .44, 8, d, false); }
  else if (m.near()) { m.cabinet({0, h - .012, 0}, hx, hz, .07, {{0, -.026}, {.030, -.026}, {.060, .010}, {.072, .09}}, l, true, 3); m.block({0, h + .055, .02}, hx - .13, .010, hz - .13, .006, l); } else m.cabinet({0, h, 0}, hx, hz, .05, {{0, -.02}, {.06, .05}}, l, true, 1);
  if (!m.near()) { m.block({0, .10, -hz + .03}, hx - .02, .10, .08, 0, k); return; }
  m.tube({{-hx + .05, h - .06, -hz - .01}, {-hx + .05, h - .01, -hz - .055}, {hx - .05, h - .01, -hz - .055}, {hx - .05, h - .06, -hz - .01}}, .013, l, 6, 2);
  for (double s : {-1., 1.}) { m.lathe({s * (hx - .045), .10, -hz + .02}, {s, 0, 0}, {{0, .10}, {.045, .10}, {.050, .075}, {.046, .03}, {.055, .0}}, 14, k, true); m.block({s * (hx - .10), .50, hz - .030}, {1, 0, 0}, unit({0, 1, .066}), .012, .36, .006, 0, b); }
  m.block({0, .70, hz - .010}, {1, 0, 0}, unit({0, 1, .066}), lidded ? .10 : .13, .055, .004, 0, g);
}
/** folded boxes tied with string, leaning back (-z) against something */
inline void card(Piece& m) {
  const double a = .30; const P3 Y = unit({0, std::cos(a), -std::sin(a)}), X{1, 0, 0}, Z = cross(X, Y); static const double S[5][4] = {{.44, .36, 0, 0}, {.38, .41, .03, .02}, {.47, .30, -.03, 0}, {.33, .37, .05, .03}, {.41, .27, -.02, 0}}; const Mat c[3] = {m.look(PAINTED, .40, .27, .155), m.look(PAINTED, .47, .33, .20), m.look(PAINTED, .33, .22, .125)};
  const int n = m.near() ? 5 : 3; for (int i = 0; i < n; i++) m.block(Y * S[i][1] + Z * (-.05 + i * .026) + P3{S[i][2], 0, .12}, unit(X + Y * S[i][3]), Y, S[i][0], S[i][1], .009, 0, c[i % 3]);
  if (m.near()) { const Mat s = m.look(PAINTED, .66, .62, .52), t = m.look(PLASTIC, .52, .40, .22); m.block(Y * .36 + Z * .066 + P3{0, 0, .12}, X, Y, .48, .004, .004, 0, s); m.block(Y * .30 + Z * .066 + P3{-.02, 0, .12}, X, Y, .004, .31, .004, 0, s); m.block(Y * .40 + Z * .063 + P3{.16, 0, .12}, X, Y, .026, .15, .002, 0, t); }
}
inline void carton(Piece& m, P3 o, double hx, double hy, double hz, double yaw, int tone, bool tape = true) {
  const P3 X{std::cos(yaw), 0, -std::sin(yaw)}, Z{std::sin(yaw), 0, std::cos(yaw)}; const Mat c = tone == 1 ? m.look(PAINTED, .47, .33, .20) : tone == 2 ? m.look(PAINTED, .62, .60, .55) : m.look(PAINTED, .39, .265, .15); m.block(o + P3{0, hy, 0}, X, {0, 1, 0}, hx, hy, hz, tape ? .004 : 0, c);
  if (m.near() && tape) { const Mat t = m.look(PLASTIC, .56, .45, .27); m.block(o + P3{0, 2 * hy + .001, 0}, X, {0, 1, 0}, hx, .001, .024, 0, t); m.block(o + P3{0, 2 * hy - .06, 0} + X * (hx + .001), X, {0, 1, 0}, .001, .06, .024, 0, t); m.block(o + P3{0, hy * 1.1, 0} + Z * (hz + .001) + X * (hx * .3), X, {0, 1, 0}, .055, .035, .001, 0, m.look(PAINTED, .68, .67, .63)); }
}
inline void mattress(Piece& m) {
  const double a = .20; const P3 X{1, 0, 0}, Y = unit({0, std::cos(a), -std::sin(a)}), Z = cross(X, Y); const Mat w = m.look(PAINTED, .60, .57, .50), s = m.look(PAINTED, .36, .40, .48), d = m.look(PAINTED, .43, .36, .26); const P3 c = Y * .69 + P3{0, .02, .15}; m.block(c, X, Y, .93, .69, .09, .035, w);
  if (m.near()) { for (double z : {-.086, .086}) m.tube({c - X * .90 - Y * .66 + Z * z, c + X * .90 - Y * .66 + Z * z, c + X * .90 + Y * .66 + Z * z, c - X * .90 + Y * .66 + Z * z, c - X * .90 - Y * .66 + Z * z}, .011, s, 5, 1); for (int i = 0; i < 4; i++) for (int j = 0; j < 3; j++) m.lathe(c + X * (-.66 + .44 * i) + Y * (-.42 + .42 * j) + Z * .0905, Z, {{0, .022}, {.004, 0}}, 6, s, true); m.lathe(c + X * .28 - Y * .22 + Z * .0905, Z, {{0, .17}, {.001, 0}}, 11, d, true); }
}
inline void seat(Piece& m) {
  const Mat c = m.look(PAINTED, .30, .13, .09), d = m.look(PAINTED, .36, .17, .12), k = m.look(WOOD, .16, .09, .05); m.block({0, .22, 0}, .40, .12, .38, .03, c); m.block({0, .62, -.31}, {1, 0, 0}, unit({0, 1, -.16}), .39, .36, .10, .05, c); for (double s : {-1., 1.}) m.block({s * .38, .40, .02}, .085, .20, .37, .045, c); m.block({.02, .39, .06}, {1, .05, 0}, {-.05, 1, .04}, .28, .075, .30, .045, d); if (m.near()) for (double x : {-.33, .33}) for (double z : {-.30, .30}) m.block({x, .05, z}, .025, .05, .025, 0, k);
}
/** a bicycle left at a pole, its front wheel gone, a lock round the frame */
inline void noWheel(Piece& m) {
  Piece b(m.near()); bicycle(b, false, false); const auto gone = [&](uint32_t k) { const auto& q = b.v[k]; const uint8_t s = b.looks[q.mat].surface; return s != TINT && std::hypot(q.p[0] - 1.05, q.p[1] - .335) < .375 && q.p[0] > .66; }; std::vector<uint32_t> keep; for (size_t t = 0; t + 2 < b.i.size(); t += 3) if (!gone(b.i[t]) && !gone(b.i[t + 1]) && !gone(b.i[t + 2])) for (int j = 0; j < 3; j++) keep.push_back(b.i[t + j]);
  const uint32_t base = (uint32_t)m.v.size(); const uint8_t l0 = (uint8_t)m.looks.size(); for (const auto& l : b.looks) m.looks.push_back(l); for (auto q : b.v) { q.mat = (uint8_t)(q.mat + l0); m.v.push_back(q); } for (uint32_t k : keep) m.i.push_back(base + k);
  // the frame sinks onto its fork's tips
  const double a = std::atan2(.335 - .03, 1.05); const float c = (float)std::cos(a), s = (float)std::sin(a); for (size_t k = base; k < m.v.size(); k++) { auto& q = m.v[k]; for (float* p : {q.p, q.n}) { const float o = p == q.p ? .335f : 0.f, x = p[0], y = p[1] - o; p[0] = x * c + y * s; p[1] = y * c - x * s + o; } }
  m.tube({{.36, .40, .03}, {.36, .52, .12}, {.44, .52, .14}, {.46, .40, .03}}, .012, m.look(PLASTIC, .03, .03, .03), 6, 2);
}
/** a panel van being unloaded: nose at +z, both rear doors folded back along its flanks, the hold open with boxes in it. 4.9 m by 1.9, 2.1 high */
inline void van(Piece& m) {
  const Mat p = m.look(ENAMEL, 0, 0, 0), dk = m.look(PLASTIC, .035, .035, .038), gl = m.look(PANE, .025, .03, .035), in = m.look(WOOD, .34, .25, .15), hole = m.look(PAINTED, .035, .034, .032), rim = m.look(STEEL, .36, .37, .38), red = m.look(PANE, .42, .02, .02), wh = m.look(PANE, .60, .61, .60); m.looks[p] = {(uint8_t)TINT, 1, 1, 1};
  const double W = .94, zb = -2.32, zc = .72, zn = 2.36, H = 2.10, F = .42; const bool n = m.near(); const double wz[2] = {-1.42, 1.62};
  if (!n) { m.block({0, (F + H) / 2, (zb + zc) / 2 + .05}, W, (H - F) / 2, (zc - zb) / 2 - .05, 0, p); works::quad(m, {-W + .06, F + .06, zb + .098}, {W - .06, F + .06, zb + .098}, {W - .06, H - .08, zb + .098}, {-W + .06, H - .08, zb + .098}, {0, 0, -1}, hole); works::quad(m, {-W, H - .02, zc}, {W, H - .02, zc}, {W * .93, 1.18, 1.62}, {-W * .93, 1.18, 1.62}, unit({0, 1, .9}), gl); m.block({0, .80, 1.54}, W, .38, .82, 0, p); for (double s : {-1., 1.}) { m.face({s * W, 1.18, zc}, {s * W, H - .02, zc}, {s * W * .97, 1.18, 1.60}, {s * W * .97, 1.18, 1.60}, {s, 0, 0}, gl); for (double z : wz) m.block({s * (W - .06), .33, z}, .09, .31, .31, 0, dk); } return; }
  for (double s : {-1., 1.}) {   // the flanks of the hold, a swage line, its door folded back
    m.block({s * (W - .03), (F + H) / 2, (zb + zc) / 2}, .03, (H - F) / 2, (zc - zb) / 2, .018, p); m.block({s * (W - .066), 1.15, (zb + zc) / 2}, .004, .66, (zc - zb) / 2 - .06, 0, in); m.block({s * (W + .035), 1.24, zb + .50}, {0, 0, 1}, {0, 1, 0}, .44, .80, .022, 0, p); m.block({s * (W + .060), 1.62, zb + .48}, .003, .26, .30, 0, gl); m.block({s * (W + .004), .46, -.35}, .012, .05, .72, 0, dk); m.block({s * (W - .04), 1.35, zb - .012}, .035, .20, .012, 0, red); m.block({s * W, 1.42, -.2}, .004, .008, .86, 0, dk); }
  m.block({0, H - .02, (zb + zc) / 2}, W - .02, .035, (zc - zb) / 2, .02, p); m.block({0, F + .03, (zb + zc) / 2}, W - .03, .03, (zc - zb) / 2, 0, in); m.block({0, 1.25, zc - .05}, W - .06, .80, .02, 0, hole); m.block({0, F - .06, zb - .05}, W - .06, .055, .07, 0, dk);
  // the cab: its side view, drawn across
  const Piece::Path r{{0, F, zc}, {0, H + .01, zc}, {0, H - .03, zc + .16}, {0, 1.24, 1.56}, {0, 1.10, 1.84}, {0, .92, 2.24}, {0, .70, zn}, {0, F - .08, zn}, {0, F - .08, zc}}; m.slice(r, -W + .02, W - .02, {0, .85, 1.35}, p, p); works::quad(m, {-W * .88, 1.27, 1.553}, {W * .88, 1.27, 1.553}, {W * .84, H - .08, zc + .215}, {-W * .84, H - .08, zc + .215}, unit({0, .72, .86}), gl);
  for (double s : {-1., 1.}) { const double x = s * (W - .012); const P3 a{x, 1.24, zc + .10}, b{x, H - .16, zc + .10}, c{x, H - .16, zc + .24}, d{x, 1.24, 1.44}; works::quad(m, a, b, c, d, {s, 0, 0}, gl); m.block({s * (W + .10), 1.36, 1.36}, .08, .14, .035, 0, dk); m.block({s * .72, .82, 2.29}, {1, 0, 0}, unit({0, 1, -.35}), .15, .08, .03, 0, wh); m.block({s * (W - .010), 1.08, zc + .16}, .006, .014, .07, 0, dk);
    for (double z : wz) { m.lathe({s * (W - .17), .33, z}, {s, 0, 0}, {{0, .32}, {.16, .32}, {.175, .21}}, 10, dk, true); m.lathe({s * (W - .17), .33, z}, {s, 0, 0}, {{.176, .21}, {.150, .15}, {.17, 0}}, 8, rim, true); m.lathe({s * (W - .02), .36, z}, {s, 0, 0}, {{.016, .39}, {.017, 0}}, 10, hole, true); } }
  m.block({0, .46, zn + .005}, W - .06, .13, .045, 0, dk); m.block({0, .80, zn - .02}, .40, .05, .01, 0, dk);
  const double y = F + .06; carton(m, {-.55, y, -1.95}, .26, .20, .30, .05, 0, false); carton(m, {-.52, y + .40, -1.90}, .22, .16, .26, -.1, 1, false); carton(m, {.45, y, -1.35}, .34, .30, .34, .0, 1, false); carton(m, {-.30, y, -1.2}, .30, .42, .30, .1, 0, false);
}
/** boxes on a hand truck, its plate at +z */
inline void trolley(Piece& m) {
  const Mat r = m.look(PAINTED, .45, .05, .035), k = m.look(PLASTIC, .03, .03, .03), s = m.look(STEEL, .5, .5, .5); for (double x : {-.17, .17}) m.tube({{x, .05, -.02}, {x, 1.05, -.13}, {x * .9, 1.20, -.24}}, .014, r, 6, 2); if (m.near()) for (double y : {.30, .60, .90}) m.tube({{-.17, y, -.045 - y * .1}, {.17, y, -.045 - y * .1}}, .010, r, 6, 1); m.block({0, .035, .14}, .22, .006, .15, 0, s); if (m.near()) for (double x : {-1., 1.}) m.lathe({x * .20, .11, -.08}, {x, 0, 0}, {{0, .11}, {.05, .11}, {.055, .06}, {.05, 0}}, 12, k, true);
  carton(m, {0, .045, .17}, .25, .17, .18, 0, 0); carton(m, {.01, .385, .16}, .23, .15, .17, .06, 1); if (m.near()) carton(m, {-.02, .685, .14}, .20, .12, .16, -.08, 2);
}
/** three stacked crates with bottles or greens, a fourth beside */
inline void crates(Piece& m) {
  const Mat q[2] = {m.look(PLASTIC, .05, .16, .09), m.look(PLASTIC, .42, .06, .04)}, d = m.look(PLASTIC, .02, .02, .02); const auto one = [&](P3 o, int t) { m.block(o + P3{0, .14, 0}, .20, .135, .15, m.near() ? .008 : 0, q[t]); if (!m.near()) return; for (double s : {-1., 1.}) for (int k = 0; k < 2; k++) { m.block(o + P3{0, .08 + k * .10, s * .151}, .16, .030, .001, 0, d); m.block(o + P3{s * .201, .08 + k * .10, 0}, .001, .030, .11, 0, d); } m.block(o + P3{0, .277, 0}, .18, .002, .13, 0, d); };
  one({-.12, 0, 0}, 0); one({-.10, .28, .01}, 0); one({-.13, .56, 0}, 1); if (m.near()) one({.33, 0, .03}, 1);
}
inline void topping(Piece& m) { const Mat w = m.look(PLASTIC, .60, .60, .57), b = m.look(PLASTIC, .035, .035, .038), c = m.look(PAINTED, .70, .69, .66), k = m.look(PAINTED, .42, .29, .17); sack(m, {.03, -.12, .02}, .20, .36, 4, w); if (!m.near()) return; sack(m, {-.13, -.10, -.06}, .13, .26, 9, b, false); m.lathe({.10, .02, -.15}, unit({.5, .8, -.3}), {{0, .030}, {.11, .042}, {.112, 0}}, 9, c, true); m.block({-.05, .06, .16}, unit({1, .3, 0}), unit({-.3, 1, .4}), .11, .08, .012, 0, k); }
inline void build(Piece& m, int k) { switch (k) {
  case CART: cart(m, false, false); break; case CART_OPEN: cart(m, false, true); break; case BIN_LIDDED: cart(m, true, false); break; case BIN_LIDDED_OPEN: cart(m, true, true); break;
  case SACK_BLACK: sack(m, {0, 0, 0}, .30, .58, 1, m.look(PLASTIC, .022, .022, .025)); break; case SACK_BLACK2: sack(m, {0, 0, 0}, .34, .46, 5, m.look(PLASTIC, .026, .027, .030)); break; case SACK_CLEAR: sack(m, {0, 0, 0}, .31, .54, 2, m.look(PLASTIC, .40, .43, .45)); break;
  case CARD: card(m); break; case CARTON: carton(m, {0, 0, 0}, .27, .19, .21, 0, 0); break; case MATTRESS: mattress(m); break; case SEAT: seat(m); break; case NOWHEEL: noWheel(m); break; case VAN: van(m); break; case TROLLEY: trolley(m); break; case CRATES: crates(m); break; case TOPPING: topping(m); break; } }
} } }  // namespace geo::fine::kerb
