// street_details.hpp — PORT-ONLY: what only shows within a few metres on bins, news boxes, letter boxes and the kiosk (furniture_fine.hpp build, `close`): bolts, rivets, hinges, locks, coin slots, a chain,
// words, litter. Surface SOME: drawn only on every fourth piece, by the piece's own number (furniture.gdshaderinc): r = which quarter, g = its red, b = its green and blue.
#pragma once
namespace geo { namespace fine {
using moto::unit;
/** lays a line of our own letters, middle at c, reading along +x and facing +z, cap high, at most `most` wide. Set by furniture_port.cpp (the letters are a heavy header) */
inline void (*WORDS)(Piece&, const char*, P3 c, double cap, double most, Mat) = nullptr;
inline void wordsAt(Piece& m, const char* t, P3 c, double cap, double most, Mat q) { if (WORDS && m.close) WORDS(m, t, c, cap, most, q); }
inline Mat some(Piece& m, int quarter, double red, double rest) { return m.look(SOME, (quarter + .5) / 4, red, rest); }
inline void boltHead(Piece& m, P3 p, P3 d, double r, Mat q) { m.lathe(p, d, {{0, r * 1.7}, {.002, r * 1.6}, {.0022, r}, {.0022 + r * .7, r * .9}, {.0022 + r * .75, 0}}, 6, q, true); }
inline void rivet(Piece& m, P3 p, P3 d, Mat q) { m.lathe(p, d, {{0, .0055}, {.0022, .0042}, {.0032, 0}}, 6, q); }
inline void hinge(Piece& m, P3 p, double half, Mat q) { m.lathe(p - P3{0, half, 0}, {0, 1, 0}, {{0, 0}, {0, .008}, {half * 2, .008}, {half * 2, 0}}, 8, q, true); m.block(p + P3{.018, 0, -.004}, .018, half, .002, .001, q); }
inline void lock(Piece& m, P3 p, Mat st, Mat dk) { m.lathe(p, {0, 0, 1}, {{0, .015}, {.005, .014}, {.006, .010}, {.0045, 0}}, 12, st, true); m.block(p + P3{0, 0, .0062}, .0013, .005, .0006, 0, dk); }
/** cups, a can, balled paper, a carton: beside a full bin and on its lid */
inline void litter(Piece& m, double r, double lid) {
  const auto cup = [&](P3 p, P3 d, int q, double red, double rest) { const Mat a = some(m, q, .72, .70), b = some(m, q, red, rest); m.lathe(p, d, {{0, 0}, {0, .029}, {.035, .034}}, 10, a, true); m.lathe(p, d, {{.035, .0345}, {.075, .039}}, 10, b, true); m.lathe(p, d, {{.075, .039}, {.10, .042}, {.104, .044}, {.112, .040}, {.112, 0}}, 10, a, true); };
  const auto ball = [&](P3 p, double s, int q, double red, double rest) { const Mat a = some(m, q, red, rest); for (int k = 0; k < 4; k++) { const double t = k * 1.9 + s * 90; m.block(p + P3{std::sin(t) * s * .3, s * .1 * k, std::cos(t) * s * .3}, unit({std::cos(t), .5 * std::sin(t * 2), std::sin(t)}), unit(cross(P3{std::cos(t), .5 * std::sin(t * 2), std::sin(t)}, P3{.3, .2, 1})), s * .7, s * .5, s * .6, s * .25, a); } };
  cup({r + .10, .036, .12}, {.7, .02, .6}, 0, .50, .07); cup({-r - .07, 0, .20}, {0, 1, 0}, 0, .10, .22); ball({r + .06, .03, -.10}, .05, 0, .62, .58); ball({.08, .03, r + .10}, .04, 0, .55, .50); m.block({-r - .16, .055, -.02}, unit({1, 0, .4}), {0, 1, 0}, .13, .055, .09, .004, some(m, 0, .36, .22)); m.block({-.10, .004, r + .13}, unit({1, 0, .5}), {0, 1, 0}, .10, .003, .07, 0, some(m, 0, .60, .58));
  cup({r + .12, .036, .05}, {-.4, .02, .8}, 2, .06, .18); ball({-.12, .03, r + .08}, .045, 2, .60, .56);
  if (lid > 0) { cup({.10, lid, .02}, {0, 1, 0}, 0, .55, .08); ball({-.08, lid + .02, .04}, .05, 0, .60, .55); m.lathe({-.02, lid, -.10}, {0, 1, 0}, {{0, 0}, {0, .028}, {.008, .033}, {.108, .033}, {.118, .027}, {.119, 0}}, 10, some(m, 2, .08, .25)); }
}
inline void streetDetails(Piece& m, int kind) {
  if (!m.close) return; const Mat st = m.look(STEEL, .56, .57, .57), dk = m.look(PLASTIC, .02, .022, .024), wh = m.look(PRINT, .78, .77, .72); const size_t k0 = m.v.size();
  if (kind == NEWS_LOW || kind == NEWS_TALL) {
    const bool tall = kind == NEWS_TALL; const double y0 = tall ? .30 : .34, y1 = tall ? 1.13 : .95, dy0 = y0 + .06, dy1 = y1 - .07, cy = (dy0 + dy1) / 2; const Mat rust = m.look(IRON, .16, .13, .11);
    for (double x : {-.15, .15}) for (double z : {-.13, .13}) boltHead(m, {x, .022, z}, {0, 1, 0}, .010, rust);
    for (double s : {-1.0, 1.0}) for (double y : {y0 + .03, cy, y1 - .03}) for (double z : {-.16, .15}) rivet(m, {s * .222, y, z}, {s, 0, 0}, st);
    lock(m, {.186, dy1 - .02, .2065}, st, dk); m.block({.0, y1 + .038, .0415}, .024, .012, .002, .001, dk); for (double x : {-.052, .052}) for (double y : {y1 + .050, y1 + .100}) rivet(m, {x, y, .043}, {0, 0, 1}, st);
    for (int q = 0; q < 4; q++) { const Mat w = some(m, q, .78, .75), i = some(m, q, .05, .05); wordsAt(m, geo::words::thing("paper.names", (size_t)q), {0, y1 + .19, -.0405}, .024, .235, w); for (int k = 0; k < (tall ? 2 : 1); k++) { const double py = tall ? cy + (k ? -.18 : .19) : cy; wordsAt(m, geo::words::thing("paper.names", (size_t)(q + k * 2) % 4), {0, py + .118, .2132}, .021, .222, w); wordsAt(m, geo::words::thing("paper.heads", (size_t)(q * 2 + k)), {0, py - .052, .2130}, .019, .245, i); } }
    // the chain round the post, off to the next box
    for (int k = 0; k < 15; k++) { const double t = k / 14.0, x = -.03 + t * .30, y = .205 - .15 * std::sin(M_PI * t * .62), a = std::atan2(-.15 * std::cos(M_PI * t * .62) * M_PI * .62, .30); const P3 d{std::cos(a), std::sin(a), 0}, u = k % 2 ? P3{0, 0, 1} : P3{-d.y, d.x, 0}, c{x, y, .066}; Piece::Path p; for (int j = 0; j <= 8; j++) { const double b = 2 * M_PI * j / 8; p.push_back(c + d * (std::cos(b) * .016) + u * (std::sin(b) * .009)); } m.pipe(p, .0028, 4, st); }
    m.block({-.035, .165, .070}, .018, .017, .008, .004, m.look(STEEL, .60, .47, .22));
  } else if (kind == DOWNTOWN_BIN) {
    for (double y : {.22, .72}) hinge(m, {-.268, y, .296}, .035, st); lock(m, {.235, .50, .291}, st, dk); for (double s : {-1.0, 1.0}) for (double z : {-.2, 0.0, .2}) { rivet(m, {s * .292, .90, z}, {s, 0, 0}, st); boltHead(m, {s * .315, .0, z}, {0, 1, 0}, .010, st); }
    m.block({0, .845, .305}, .19, .006, .010, .003, st); wordsAt(m, geo::words::thing("bin.litter"), {0, .575, .297}, .040, .15, m.look(PRINT, .03, .12, .07)); wordsAt(m, geo::words::thing("bin.motto"), {0, .527, .297}, .013, .16, m.look(PRINT, .03, .12, .07)); litter(m, .30, 1.20);
  } else if (kind == BIG_BELLY) {
    for (double s : {-1.0, 1.0}) for (double z : {-.24, .24}) { m.block({s * .335, .018, z}, .030, .018, .030, .004, st); boltHead(m, {s * .345, .036, z}, {0, 1, 0}, .010, st); }
    for (double x : {-.27, .27}) for (double y : {.14, .80, .87, 1.04}) rivet(m, {x, y, .337}, {0, 0, 1}, st); wordsAt(m, geo::words::thing("bin.trash"), {0, .855, .3385}, .038, .3, wh); wordsAt(m, geo::words::thing("bin.pull"), {0, 1.030, .3385}, .018, .2, wh); litter(m, .34, 0);
  } else if (kind == USPS_BOX) {
    for (double x : {-.235, .235}) for (double z : {-.21, .21}) boltHead(m, {x + (x > 0 ? .030 : -.030), .016, z}, {0, 1, 0}, .009, st); for (double y : {.48, .76}) hinge(m, {-.236, y, .268}, .040, st); lock(m, {.17, .565, .266}, st, dk);
    for (double s : {-1.0, 1.0}) { for (double y : {.26, .50, .98}) for (double z : {-.22, .22}) rivet(m, {s * .285, y, z}, {s, 0, 0}, st); rivet(m, {s * .19, .985, .264}, {0, 0, 1}, st); }
    const Mat b = m.look(PRINT, .03, .06, .20); wordsAt(m, geo::words::thing("post.letters"), {0, .945, .2665}, .040, .3, b); wordsAt(m, geo::words::thing("post.times"), {0, .885, .2665}, .013, .34, b);
  } else if (kind == POSTE_BOX) {   // (built here facing +z, turned to +x as the box)
    const Mat i = m.look(PRINT, .05, .06, .12); wordsAt(m, geo::words::thing("post.box"), {0, .848, .1962}, .015, .2, i); wordsAt(m, geo::words::thing("post.city"), {.09, 1.105, .1932}, .018, .12, i); wordsAt(m, geo::words::thing("post.elsewhere"), {-.09, 1.105, .1932}, .018, .12, i); lock(m, {.17, .945, .194}, st, dk); for (double y : {.90, 1.12}) hinge(m, {-.212, y, .194}, .028, m.look(STUCK));
    for (double x : {-.20, .20}) for (double y : {.84, 1.19}) rivet(m, {x, y, .190}, {0, 0, 1}, st); for (int k = 0; k < 4; k++) { const double a = M_PI / 4 + k * M_PI / 2; boltHead(m, {std::cos(a) * .105, .012, std::sin(a) * .105}, {0, 1, 0}, .010, st); } m.turn(k0, M_PI / 2);
  } else if (kind == HOOP_BIN) { for (int k = 0; k < 3; k++) { const double a = k * 2.1; boltHead(m, {std::cos(a) * .043, .012, -.265 + std::sin(a) * .043}, {0, 1, 0}, .007, st); } m.lathe({0, .905, -.29}, {0, 1, 0}, {{0, .03}, {.02, .03}}, 12, st, true); wordsAt(m, geo::words::thing("bin.city"), {0, 1.03, -.2545}, .030, .19, wh); litter(m, .16, 0); }
}
}}  // namespace geo::fine
