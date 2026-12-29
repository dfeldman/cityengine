import os
def ed(f,*prs):
    s=open(f).read()
    for a,b in prs:
        if b in s and a not in b.replace(a,'',1) and s.count(b): continue
        assert s.count(a)==1,(f,s.count(a),a[:60]); s=s.replace(a,b)
    open(f+'.k2','w').write(s); os.replace(f+'.k2',f)
ed('geo/furniture_marks.hpp',('KINDS = KERB + 16 };','SF_STAND = KERB + 16, SF_COLUMN, KINDS };   // (the news kiosk of San Francisco, open and shut)'))
ed('geo/furniture_fine.hpp',('case MORRIS: morris(m); break;','case MORRIS: morris(m); break; case SF_STAND: sfKiosk(m, true); break; case SF_COLUMN: sfKiosk(m, false); break;'))
ed('geo/walk_posts.hpp',('|| k == NEWSSTAND || k == MORRIS','|| k == NEWSSTAND || k == SF_STAND || k == SF_COLUMN || k == MORRIS'))
ed('geo/furniture_clear.hpp',('return k == PARIS_SHELTER ||','return k == NEWSSTAND || k == SF_STAND || k == SF_COLUMN || k == PARIS_SHELTER ||'),
 ('  int moved = 0, gone = 0; if (solid.empty()) return {0, 0};','  int moved = 0, gone = 0; std::vector<Block> all = solid; for (const Mark& m : marks) if (m.kind == NEWSSTAND || m.kind == SF_STAND || m.kind == SF_COLUMN) all.push_back(blockOf(m)); if (all.empty()) return {0, 0};   // (a kiosk keeps its place, loose things make way)'),
 ('for (const Block& s : solid) if','for (const Block& s : all) if'))
ed('geo/models.hpp',('inline void kiosk(MeshBuilder& out) {','inline void sfStand(MeshBuilder& out) { fine::mark(out, fine::SF_STAND); }   // (port: geo/kiosk_spots.hpp)\ninline void sfColumn(MeshBuilder& out) { fine::mark(out, fine::SF_COLUMN); }\ninline void kiosk(MeshBuilder& out) {'))
ed('geo/furniture_fine2.hpp',('/** the Morris column, 1.2 m across','''/** San Francisco's kiosk of 1995 (the city's papers: round, 5'5" across, 14'4" high, green enamel with gold accents, fluting, a turret with its knob, three lit panels): open, two doors swung wide, it is a newsstand toward +z; shut, a column of posters */
inline void sfKiosk(Piece& m, bool open) {
  using namespace geo::newskiosk::sf;
  const Mat g = m.look(PAINTED, .055, .165, .115), g2 = m.look(PAINTED, .075, .21, .15), dk = m.look(PLASTIC, .02, .025, .022), in = m.look(PAINTED, .40, .37, .30), go = m.look(STEEL, .66, .50, .19), w = m.look(WOOD, .36, .24, .15); const bool n = m.near(); const int sg = n ? 32 : 12;
  const auto arc = [&](double a0, double a1, double r, double y0, double y1, double sgn, Mat c) { const int N = std::max(2, (int)std::ceil((a1 - a0) / (2 * M_PI) * sg)); for (int k = 0; k < N; k++) { const double p = a0 + (a1 - a0) * k / N, q = a0 + (a1 - a0) * (k + 1) / N; const P3 A{r * std::sin(p), y0, r * std::cos(p)}, B{r * std::sin(q), y0, r * std::cos(q)}, C{B.x, y1, B.z}, D{A.x, y1, A.z}; const P3 nn{sgn * std::sin((p + q) / 2), 0, sgn * std::cos((p + q) / 2)}; if (sgn > 0) m.face(A, B, C, D, nn, c); else m.face(B, A, D, C, nn, c); } };
  m.turned({0, 0, 0}, {{0, R + .06}, {.12, R + .06}, {.15, R + .02}, {.20, R}}, sg, dk); const double top = 3.42;
  if (!open) arc(0, 2 * M_PI, R, .18, top, 1, g);
  else { arc(OA, 2 * M_PI - OA, R, .18, top, 1, g); arc(-OA, OA, R, HEAD, top, 1, g); arc(-OA, OA, R, .18, SILL - .02, 1, g); arc(OA, 2 * M_PI - OA, R - .03, SILL, HEAD, -1, in);
    m.block({0, (SILL + HEAD) / 2, BACK}, .74, (HEAD - SILL) / 2, .012, 0, in); m.block({0, SILL, .16}, .70, .018, .40, .005, w); m.block({0, HEAD + .01, .05}, .70, .012, .40, 0, in);
    for (int k : {-1, 1}) { const double c = std::cos(WA), s = std::sin(WA); const P3 X{k * c, 0, s}, mid{k * HX + k * c * DOOR / 2, 1.24, HZ + s * DOOR / 2}; m.block(mid, X, {0, 1, 0}, DOOR / 2, .98, .018, .006, g); if (n) { m.block(mid + P3{k * s * .024, 0, -c * .024}, X, {0, 1, 0}, DOOR / 2 - .07, .86, .006, .004, g2); for (double y : {.42, 2.06}) m.tube({{k * HX, y - .06, HZ}, {k * HX, y + .06, HZ}}, .022, go, 8, 1); } } }
  const int F = 6; for (int k = 0; k < F; k++) { const double a = (k + .5) * M_PI / 3; if (open && std::fabs(std::remainder(a, 2 * M_PI)) < OA - .1) continue; const double x = std::sin(a) * (R + .005), z = std::cos(a) * (R + .005); m.tube({{x, .18, z}, {x, top, z}}, .040, g2, n ? 8 : 4, 1); if (n) for (double y : {.30, 2.0, top - .10}) m.turned({x, y, z}, {{0, .040}, {.012, .055}, {.035, .055}, {.047, .040}}, 8, go); }
  for (int k : {1, 3, 5}) { if (open && k == 0) continue; const size_t k0 = m.v.size(); if (!(open && k == 5) || true) { m.block({0, 1.80, R * .866 + .06}, PW + .05, 1.50, .030, .008, dk); for (double s : {-1., 1.}) m.block({s * (PW + .05), 1.80, R * .866 + .07}, .022, 1.52, .040, .006, g2); for (double y : {.29, 3.31}) m.block({0, y, R * .866 + .07}, PW + .07, .022, .040, .006, g2); } m.turn(k0, k == 1 ? 2.0944 : k == 3 ? M_PI : -2.0944); }
  m.turned({0, 0, 0}, {{top, R}, {top + .03, R + .06}, {top + .08, R + .07}, {top + .12, R + .15}, {top + .19, R + .16}, {top + .21, R + .10}}, sg, g); m.turned({0, 0, 0}, {{top + .085, R + .080}, {top + .11, R + .10}}, sg, go);
  m.turned({0, 0, 0}, {{top + .20, R + .11}, {top + .27, .74}, {top + .38, .56}, {top + .52, .38}, {top + .60, .27}, {top + .66, .25}}, sg, g2); m.turned({0, 0, 0}, {{top + .66, .27}, {top + .69, .28}, {top + .71, .17}, {top + .77, .13}, {top + .80, .06}}, n ? 16 : 6, g); m.turned({0, 0, 0}, {{top + .79, .03}, {top + .82, .07}, {top + .87, .085}, {top + .92, .05}, {top + .95, 0}}, n ? 12 : 5, go);
  if (n) for (int k = 0; k < 12; k++) { const size_t k0 = m.v.size(); m.bar({{0, top + .215, R + .09}, {0, top + .275, .745}, {0, top + .385, .565}, {0, top + .525, .385}, {0, top + .62, .27}}, {1, 0, 0}, .028, .014, g, 1); m.turn(k0, k * M_PI / 6); }
}
/** the Morris column, 1.2 m across'''))
ed('geo/kiosk_racks.hpp',('struct Racks {\n','''namespace sf {   // San Francisco's round kiosk (furniture_fine2.hpp sfKiosk): its radius, the half angle of its opening, the doors and their swing, the posters' half width; the page kiosk-sf.webp
constexpr double R = .825, OA = 1.05, HX = .716, HZ = .410, SILL = .84, HEAD = 2.24, BACK = -.30, WA = .50, DOOR = .74, PW = .50; constexpr int MAGS = 60, FLOWERS = 60, SNACKS = 64, COFFEE = 66, GIFTS = 68, MAPS = 71;
}
struct Racks {
'''),
 ('uint32_t r; int faces = 0;','uint32_t r; int faces = 0, mags = MAGS;'),
 ('int cell = (int)(dice() * MAGS);\n','int cell = (int)(dice() * mags);\n'),('if (j % 2 == 0) cell = (int)(dice() * MAGS);','if (j % 2 == 0) cell = (int)(dice() * mags);'),('cell = (cell + 1) % MAGS;','cell = (cell + 1) % mags;'),
 ('    return faces;\n  }\n','''    return faces;
  }
  /** a shelf front of goods: cells side by side from `first`, `count` kinds */
  void goods(const Board& b, double wide, double h, int n, int rows, int first, int count) { for (int j = 0; j < rows; j++) for (int i = 0; i < n; i++) sheet(b, -wide / 2 + wide * (i + .5) / n, h * (j + .5) / rows, .014, wide / n - .01, h / rows - .02, first + (int)(dice() * count) % count); }
  /** San Francisco: more than half sell papers; the others flowers, coffee, or snacks and souvenirs, as the rolled kind says */
  int sfAll() {
    using namespace sf; mags = sf::MAGS; const double what = dice(); const int k = what < .58 ? 0 : what < .74 ? 1 : what < .87 ? 2 : 3; const Board back{0, sf::SILL + .08, sf::BACK + .02, 0, .04}; const double DH = 1.80;
    const auto door = [&](int s) { const double c = std::cos(WA), n = std::sin(WA), mx = s * HX + s * c * DOOR / 2 - s * n * .022, mz = HZ + n * DOOR / 2 + c * .022; return Board{mx, .32, mz, -s * WA, .02}; };
    if (k == 0) { rack(back, 1.30, 7, 8, .140, .28, 0); for (int s : {-1, 1}) rack(door(s), DOOR - .06, 3, 10, .160, .28, 2); for (int j = 0; j < 3; j++) pile(-.42 + j * .42, .33, (dice() - .5) * .12, .03 + .09 * dice(), PAPER0 + (int)(dice() * PAPERS)); }
    else if (k == 1) { goods(back, 1.34, 1.28, 3, 2, FLOWERS, 4); for (int s : {-1, 1}) goods(door(s), DOOR - .06, DH, 2, 4, FLOWERS, 4); goods({0, sf::SILL + .02, .46, 0, .9}, 1.30, .42, 4, 1, FLOWERS, 4); }
    else if (k == 2) { goods(back, 1.34, 1.28, 2, 1, COFFEE, 2); goods(door(-1), DOOR - .06, DH, 1, 2, COFFEE, 2); rack(door(1), DOOR - .06, 3, 10, .160, .28, 2); }
    else { goods(back, 1.34, 1.28, 3, 2, GIFTS, 3); goods(door(-1), DOOR - .06, DH, 1, 2, SNACKS, 2); goods(door(1), DOOR - .06, DH, 2, 4, MAPS, 4); }
    sheet({0, sf::HEAD - .02, .10, 0, -M_PI / 2}, 0, 0, 0, .80, .16, LAMP);
    for (int j = 0; j < 5; j++) { const double a = (j - 2) * .33, q = .16; const Board b{std::sin(a) * (R + .012), 2.72, std::cos(a) * (R + .012), a, 0}; const int strip = k == 0 ? 0 : k; sheet(b, 0, 0, 0, 2 * (R + .012) * std::tan(q + .005), .30, SIGNS, 0, 1 - (strip + 1) / 6.0, 1 - strip / 6.0, 0, j / 5., (j + 1) / 5.); }   // the sign bends round the drum
    return faces;
  }
'''),
 ('}  // namespace geo::kiosk','inline int racksSf(MeshBuilder& out, double x, double ground, double z, double nx, double nz, double seed) { return Racks(out, x, ground, z, nx, nz, seed).sfAll(); }\n}  // namespace geo::kiosk'))
ed('geo/city_state.hpp',('    // a newsstand by every métro station (city.ts:2870)','''    if (regionId == "san-francisco") { const auto [tx, tz] = keyTile(t.key); for (const auto& s : kiosk_spots::SF) if (!s.mapped) { const auto [sx, sz] = kiosk_spots::at(*this, s.lat, s.lon); const double kx = sx + std::sin(s.bearing) * 17, kz = sz + std::cos(s.bearing) * 17; if (std::floor(kx / TILE) != tx || std::floor(kz / TILE) != tz) continue;   // (port) the city's own kiosks that OSM lacks, on the first named street of their corner
      PackedFurniture k; k.x = kx; k.z = kz; k.kind = s.news ? "kiosk" : "column"; bucket(pointsIn, k.x, k.z, k); if (mine) mine->points.push_back({keyAt(k.x, k.z), k}); } }
    // a newsstand by every métro station (city.ts:2870)'''))
s=open('geo/city_state.hpp').read()
if 'kiosk_spots.hpp' not in s: i=s.index('#include "'); open('geo/city_state.hpp.k2','w').write(s[:i]+'#include "kiosk_spots.hpp"\n'+s[i:]); os.replace('geo/city_state.hpp.k2','geo/city_state.hpp')
ed('geo/city_clutter.hpp',('      else if (f.kind == "column" && fine::collecting) {','''      else if (american && c.regionId == "san-francisco" && fine::collecting && (f.kind == "column" || f.kind == "kiosk")) { const double sd = jsRound(f.x * 7 + f.z * 11); const bool open = f.kind == "kiosk" || kiosk_spots::newsAt(c, f.x, f.z);   // (port) the round green kiosks: geo/kiosk_spots.hpp
        model = PlaceFn([sd, open](MeshBuilder& o) { if (open) { sfStand(o); afficheFace(o, "kiosk-sf", 0, 0, 0, 0, 1, 1, 1, sd); } else sfColumn(o); for (int k = 0; k < 3; k++) for (int r = 0; r < 2; r++) { const double a = M_PI + (k - 1) * 2.0944, d = newskiosk::sf::R * .866 + .094; afficheFace(o, "portrait", std::sin(a) * d, r ? 2.54 : 1.06, std::cos(a) * d, std::sin(a), std::cos(a), .49, .72, sd + k * 5 + r * 3); } }); }
      else if (f.kind == "column" && fine::collecting) {'''),
 ('      if (f.kind == "postbox" && parisStreet) {\n        auto nrs','''      if (fine::collecting && kiosk_spots::SETTLE && (f.kind == "kiosk" || (f.kind == "column" && c.regionId == "san-francisco"))) {   // (port) its bay to the pavement, clear of everything
        const bool sfo = c.regionId == "san-francisco"; const auto p = kiosk_spots::settle(c, pointKerb, inBlock0, px, pz, sfo ? kiosk_spots::Size{1.38, .92, .80} : kiosk_spots::Size{1.35, 1.25, 1.85}, sfo); if (!p.ok && sfo) continue; px = p.x; pz = p.z; turn = p.yaw - heading;
      }
      if (f.kind == "postbox" && parisStreet) {
        auto nrs'''))
ed('godot/src/affiches_port.h',('    geo::MeshBuilder& o = f.lit ? out.lit','    if (f.family == "kiosk-sf") { geo::newskiosk::racksSf(out.kiosk, f.x, ground(f.ax.value_or(f.x), f.az.value_or(f.z)) + f.y, f.z, f.nx, f.nz, f.seed); out.sf = true; continue; }\n    geo::MeshBuilder& o = f.lit ? out.lit'),('kiosk; long faces = 0;','kiosk; long faces = 0; bool sf = false;'))
ed('godot/src/ground_port.h',('need(out, "kiosk", gq::cfg().mobile || !gq::cfg().litter ? "/public/affiches/kiosk-lo.webp" : "/public/affiches/kiosk.webp", true);','need(out, "kiosk", std::string("/public/affiches/kiosk") + (am.sf ? "-sf" : "") + (gq::cfg().mobile || !gq::cfg().litter ? "-lo.webp" : ".webp"), true);'))
ed('tests/ad_plan_city.cpp',('if (f.family != "kiosk")','if (f.family != "kiosk" && f.family != "kiosk-sf")'))
